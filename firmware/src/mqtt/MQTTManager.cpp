
#include "MQTTManager.h"

#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include <time.h>
#include <string.h>

#include "../../include/config.h"
#include "../../include/version.h"
#include "../../include/certs/emqx_ca.h"

#include "../config/DeviceConfig.h"
#include "../utils/Logger.h"


namespace {

    MQTTManager* mqttInstance = nullptr;

    // EMQX CA certificate used for TLS verification.
    BearSSL::X509List emqxTrustAnchor(EMQX_CA_CERT);

    constexpr unsigned long NTP_SYNC_TIMEOUT_MS = 20000;

    constexpr time_t MIN_VALID_TIME = 1700000000;

}


bool MQTTManager::begin(const DeviceSettings& settings) {

    Logger::info("Initializing MQTT manager...");

    // Validate MQTT configuration.
    if (
        settings.mqttBrokerHost[0] == '\0' ||
        settings.mqttBrokerPort == 0 ||
        settings.mqttUsername[0] == '\0' ||
        strlen(settings.mqttBrokerHost) >= sizeof(brokerHost) ||
        strlen(settings.mqttUsername) >= sizeof(mqttUsername) ||
        strlen(settings.mqttPassword) >= sizeof(mqttPassword)
    ) {

        Logger::error("Invalid MQTT configuration");

        return false;
    }

    // Copy configuration into MQTT manager.
    strlcpy(
        brokerHost,
        settings.mqttBrokerHost,
        sizeof(brokerHost)
    );

    strlcpy(
        mqttUsername,
        settings.mqttUsername,
        sizeof(mqttUsername)
    );

    strlcpy(
        mqttPassword,
        settings.mqttPassword,
        sizeof(mqttPassword)
    );

    brokerPort = settings.mqttBrokerPort;

    configurationAvailable = true;

    mqttInstance = this;

    mqttClient.setClient(secureClient);

    mqttClient.setServer(
        brokerHost,
        brokerPort
    );

    mqttClient.setCallback(messageCallback);

    mqttClient.setBufferSize(512);

    mqttClient.setKeepAlive(30);

    mqttClient.setSocketTimeout(10);

    // Start NTP time synchronization.
    configTime(
        0,
        0,
        "pool.ntp.org",
        "time.google.com"
    );

    Logger::info("MQTT manager initialized");

    return true;
}


void MQTTManager::update() {

    if (!configurationAvailable) {
        return;
    }

    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    if (!mqttClient.connected()) {

        const unsigned long now = millis();

        if (
            now - lastReconnectAttempt >=
            AppConfig::MQTT_RECONNECT_INTERVAL
        ) {

            lastReconnectAttempt = now;

            connect();
        }

        return;
    }

    // Process incoming MQTT messages.
    mqttClient.loop();
}


bool MQTTManager::synchronizeTime() {

    if (timeSynchronized) {
        return true;
    }

    Logger::info("Waiting for NTP time synchronization");

    const unsigned long startTime = millis();

    while (
        millis() - startTime < NTP_SYNC_TIMEOUT_MS
    ) {

        time_t currentTime = time(nullptr);

        if (currentTime >= MIN_VALID_TIME) {

            timeSynchronized = true;

            Logger::info("NTP time synchronized");

            return true;
        }

        delay(250);
        yield();
    }

    Logger::error("NTP time synchronization failed");

    return false;
}


bool MQTTManager::connect() {

    if (
        !configurationAvailable ||
        WiFi.status() != WL_CONNECTED
    ) {
        return false;
    }

    // Certificate validation requires valid system time.
    if (!synchronizeTime()) {
        return false;
    }

    // Configure EMQX CA certificate verification.
    secureClient.setTrustAnchors(&emqxTrustAnchor);

    Logger::info("Connecting to EMQX Cloud");

    const bool connected = mqttClient.connect(
        DEVICE_ID,
        mqttUsername,
        mqttPassword,
        AppConfig::MQTT_TOPIC_AVAILABILITY,
        1,
        true,
        "offline"
    );

    if (!connected) {

        char errorMessage[48];

        snprintf(
            errorMessage,
            sizeof(errorMessage),
            "MQTT connection failed: %d",
            mqttClient.state()
        );

        Logger::error(errorMessage);

        return false;
    }

    Logger::info("Connected to EMQX Cloud");

    // Publish retained online availability.
    mqttClient.publish(
        AppConfig::MQTT_TOPIC_AVAILABILITY,
        "online",
        true
    );

    /*
     * Clear any old retained motor command.
     *
     * This prevents an old retained ON command from being
     * delivered when the ESP8266 subscribes again.
     */
    mqttClient.publish(
        AppConfig::MQTT_TOPIC_MOTOR_COMMAND,
        "",
        true
    );

    // Subscribe to motor commands.
    const bool motorSubscribed = mqttClient.subscribe(
        AppConfig::MQTT_TOPIC_MOTOR_COMMAND,
        1
    );

    // Subscribe to OTA commands.
    const bool otaSubscribed = mqttClient.subscribe(
        AppConfig::MQTT_TOPIC_OTA_COMMAND,
        1
    );

    if (motorSubscribed) {

        Logger::info("Subscribed to motor command topic");

    } else {

        Logger::error("Motor command subscription failed");
    }

    if (otaSubscribed) {

        Logger::info("Subscribed to OTA command topic");

    } else {

        Logger::error("OTA command subscription failed");
    }

    return motorSubscribed && otaSubscribed;
}


void MQTTManager::messageCallback(
    char* topic,
    byte* payload,
    unsigned int length
) {

    if (mqttInstance != nullptr) {

        mqttInstance->handleMessage(
            topic,
            payload,
            length
        );
    }
}


void MQTTManager::handleMessage(
    char* topic,
    byte* payload,
    unsigned int length
) {

    if (messageHandler != nullptr) {

        messageHandler(
            topic,
            payload,
            length
        );
    }
}


void MQTTManager::setMessageCallback(
    MessageHandler callback
) {

    messageHandler = callback;
}


bool MQTTManager::publishMotorState(
    bool isRunning,
    unsigned long remainingRuntimeMs
) {

    if (!mqttClient.connected()) {
        return false;
    }

    JsonDocument document;

    document["state"] = isRunning ? "ON" : "OFF";

    // Round up to the next whole second.
    document["remaining_runtime_seconds"] =
        (remainingRuntimeMs + 999UL) / 1000UL;

    char payload[128];

    const size_t payloadLength = serializeJson(
        document,
        payload,
        sizeof(payload)
    );

    if (
        payloadLength == 0 ||
        payloadLength >= sizeof(payload)
    ) {

        Logger::error("Failed to serialize motor state");

        return false;
    }

    const bool published = mqttClient.publish(
        AppConfig::MQTT_TOPIC_MOTOR_STATE,
        payload,
        true
    );

    if (published) {

        Logger::info("Motor state published");

    } else {

        Logger::warning("Motor state publishing failed");
    }

    return published;
}


bool MQTTManager::publishDeviceState(
    bool wifiConnected,
    bool mqttConnected,
    const char* localIp,
    bool motorRunning
) {

    if (!mqttClient.connected()) {
        return false;
    }

    JsonDocument document;

    document["device_id"] = DEVICE_ID;
    document["device_name"] = DEVICE_NAME;
    document["firmware_version"] = FIRMWARE_VERSION;

    document["wifi_connected"] = wifiConnected;
    document["mqtt_connected"] = mqttConnected;

    document["local_ip"] = localIp;

    document["motor_state"] =
        motorRunning ? "ON" : "OFF";

    char payload[256];

    const size_t payloadLength = serializeJson(
        document,
        payload,
        sizeof(payload)
    );

    if (
        payloadLength == 0 ||
        payloadLength >= sizeof(payload)
    ) {

        Logger::error("Failed to serialize device state");

        return false;
    }

    const bool published = mqttClient.publish(
        AppConfig::MQTT_TOPIC_DEVICE_STATE,
        payload,
        true
    );

    if (published) {

        Logger::info("Device state published");

    } else {

        Logger::warning("Device state publishing failed");
    }

    return published;
}


bool MQTTManager::publishFirmwareStatus(
    const char* status,
    const char* targetVersion,
    const char* message
) {

    if (!mqttClient.connected()) {
        return false;
    }

    JsonDocument document;

    document["status"] = status;
    document["current_version"] = FIRMWARE_VERSION;

    if (
        targetVersion != nullptr &&
        targetVersion[0] != '\0'
    ) {
        document["target_version"] = targetVersion;
    }

    if (
        message != nullptr &&
        message[0] != '\0'
    ) {
        document["message"] = message;
    }

    char payload[256];

    const size_t payloadLength = serializeJson(
        document,
        payload,
        sizeof(payload)
    );

    if (
        payloadLength == 0 ||
        payloadLength >= sizeof(payload)
    ) {

        Logger::error("Failed to serialize firmware status");

        return false;
    }

    const bool published = mqttClient.publish(
        AppConfig::MQTT_TOPIC_FIRMWARE_STATE,
        payload,
        true
    );

    if (published) {

        Logger::info("Firmware status published");

    } else {

        Logger::warning("Firmware status publishing failed");
    }

    return published;
}


bool MQTTManager::isConnected() {

    return mqttClient.connected();
}
