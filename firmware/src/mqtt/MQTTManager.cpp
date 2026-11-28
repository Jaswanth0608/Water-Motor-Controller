
#include "MQTTManager.h"

#include <ESP8266WiFi.h>
#include <time.h>

#include "../../include/config.h"
#include "../../include/secrets.h"
#include "../../include/certs/emqx_ca.h"

#include "../utils/Logger.h"

namespace {

    MQTTManager* mqttInstance = nullptr;

    // EMQX CA certificate used for TLS server verification.
    BearSSL::X509List emqxTrustAnchor(EMQX_CA_CERT);

    constexpr unsigned long NTP_SYNC_TIMEOUT_MS = 20000;

    // Reject obviously invalid system time.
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

    // Start asynchronous NTP time synchronization.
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

    // Process incoming and outgoing MQTT packets.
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

    // TLS certificate validation requires valid system time.
    if (!synchronizeTime()) {
        return false;
    }

    // Configure CA certificate verification.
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

    // Publish retained online status.
    mqttClient.publish(
        AppConfig::MQTT_TOPIC_AVAILABILITY,
        "online",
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

    Logger::info("MQTT message received");

    Logger::info(topic);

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


bool MQTTManager::isConnected() {

    return mqttClient.connected();
}
