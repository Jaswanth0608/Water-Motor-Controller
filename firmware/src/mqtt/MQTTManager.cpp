
#include "MQTTManager.h"

#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include <time.h>

#include "../../include/config.h"
#include "../../include/secrets.h"
#include "../../include/certs/emqx_ca.h"

#include "../utils/Logger.h"

namespace {

    MQTTManager* mqttInstance = nullptr;

    // EMQX CA certificate used for TLS verification.
    BearSSL::X509List emqxTrustAnchor(EMQX_CA_CERT);

    constexpr unsigned long NTP_SYNC_TIMEOUT_MS = 20000;

    constexpr time_t MIN_VALID_TIME = 1700000000;

}

void MQTTManager::begin() {

    mqttInstance = this;

    mqttClient.setClient(secureClient);

    mqttClient.setServer(
        MQTT_BROKER_HOST,
        MQTT_BROKER_PORT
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
}


void MQTTManager::update() {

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

    if (WiFi.status() != WL_CONNECTED) {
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
        MQTT_USERNAME,
        MQTT_PASSWORD,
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
    const bool subscribed = mqttClient.subscribe(
        AppConfig::MQTT_TOPIC_MOTOR_COMMAND,
        1
    );

    if (subscribed) {

        Logger::info("Subscribed to motor command topic");

    } else {

        Logger::error("Motor command subscription failed");
    }

    return subscribed;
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

    if (payloadLength == 0 || payloadLength >= sizeof(payload)) {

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

bool MQTTManager::isConnected() {

    return mqttClient.connected();
}
