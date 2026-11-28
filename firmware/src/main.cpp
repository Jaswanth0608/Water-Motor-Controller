
#include <Arduino.h>
#include <ArduinoJson.h>
#include <string.h>

#include "config.h"

#include "utils/Logger.h"
#include "wifi/WiFiManager.h"
#include "motor/MotorController.h"
#include "mqtt/MQTTManager.h"


// Application components.
WiFiManager wifiManager;
MotorController motorController;
MQTTManager mqttManager;


// Track the last reported motor state.
bool lastMotorState = false;

// Track MQTT connection transitions.
bool lastMqttConnected = false;


// Publish the current motor state.
void publishCurrentMotorState() {

    mqttManager.publishMotorState(
        motorController.isRunning(),
        motorController.getRemainingRuntime()
    );
}


// Publish the current device state.
void publishCurrentDeviceState() {

    String localIp = wifiManager.getLocalIP().toString();

    mqttManager.publishDeviceState(
        wifiManager.isConnected(),
        mqttManager.isConnected(),
        localIp.c_str(),
        motorController.isRunning()
    );
}


// Handle incoming MQTT messages.
void onMqttMessage(
    char* topic,
    byte* payload,
    unsigned int length
) {

    // Accept only the motor command topic.
    if (
        strcmp(
            topic,
            AppConfig::MQTT_TOPIC_MOTOR_COMMAND
        ) != 0
    ) {

        Logger::warning("Unknown MQTT topic");

        return;
    }

    // Protect against oversized messages.
    if (length == 0 || length > 512) {

        Logger::warning("Invalid MQTT payload size");

        return;
    }

    // Parse JSON.
    JsonDocument document;

    DeserializationError error = deserializeJson(
        document,
        payload,
        length
    );

    if (error) {

        Logger::error("Invalid MQTT JSON payload");

        return;
    }

    // Validate action.
    JsonVariantConst actionValue = document["action"];

    if (!actionValue.is<const char*>()) {

        Logger::warning("Missing or invalid action");

        return;
    }

    const char* action = actionValue.as<const char*>();

    bool commandAccepted = false;


    // Handle ON command.
    if (strcmp(action, "ON") == 0) {

        JsonVariantConst durationValue =
            document["duration_seconds"];

        // Timed ON command.
        if (!durationValue.isNull()) {

            if (!durationValue.is<unsigned long>()) {

                Logger::warning("Invalid motor duration");

                return;
            }

            const unsigned long durationSeconds =
                durationValue.as<unsigned long>();

            const unsigned long maxDurationSeconds =
                AppConfig::MOTOR_MAX_RUNTIME_MS / 1000UL;

            if (
                durationSeconds == 0 ||
                durationSeconds > maxDurationSeconds
            ) {

                Logger::warning(
                    "Requested motor duration is outside allowed limits"
                );

                return;
            }

            const unsigned long durationMs =
                durationSeconds * 1000UL;

            commandAccepted = motorController.turnOnFor(
                durationMs
            );

        } else {

            // ON command using the configured maximum runtime.
            commandAccepted = motorController.turnOn();
        }
    }

    // Handle OFF command.
    else if (strcmp(action, "OFF") == 0) {

        if (!document["duration_seconds"].isNull()) {

            Logger::warning(
                "Duration is not supported for OFF command"
            );

            return;
        }

        motorController.turnOff();

        commandAccepted = true;
    }

    // Reject unsupported actions.
    else {

        Logger::warning("Unsupported motor action");

        return;
    }


    if (commandAccepted) {

        Logger::info("Motor command accepted");

    } else {

        Logger::warning("Motor command rejected");
    }


    // Publish actual motor and device states.
    publishCurrentMotorState();

    publishCurrentDeviceState();

    lastMotorState = motorController.isRunning();
}


void setup() {

    Logger::begin(AppConfig::SERIAL_BAUD_RATE);

    Logger::info("Starting Water Motor Controller");

    Serial.print("[INFO] Firmware Version: ");
    Serial.println(FIRMWARE_VERSION);

    Serial.print("[INFO] Device ID: ");
    Serial.println(DEVICE_ID);


    // Initialize motor controller.
    motorController.begin();


    // Initialize Wi-Fi.
    wifiManager.begin();


    // Register application MQTT callback.
    mqttManager.setMessageCallback(onMqttMessage);


    // Initialize MQTT manager.
    mqttManager.begin();
}


void loop() {

    // Maintain Wi-Fi connection.
    wifiManager.update();


    // Maintain MQTT connection and process messages.
    mqttManager.update();


    // Handle motor runtime and automatic shutdown.
    motorController.update();


    const bool mqttConnected = mqttManager.isConnected();

    const bool currentMotorState = motorController.isRunning();


    // Publish current states after MQTT reconnects.
    if (mqttConnected && !lastMqttConnected) {

        publishCurrentMotorState();

        publishCurrentDeviceState();

        lastMotorState = currentMotorState;
    }


    // Detect automatic motor state changes.
    if (
        mqttConnected &&
        currentMotorState != lastMotorState
    ) {

        publishCurrentMotorState();

        publishCurrentDeviceState();

        lastMotorState = currentMotorState;
    }


    lastMqttConnected = mqttConnected;

    yield();
}
