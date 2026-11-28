
#include <Arduino.h>
#include <ArduinoJson.h>
#include <string.h>
#include <Updater.h>

#include "config.h"

#include "utils/Logger.h"
#include "wifi/WiFiManager.h"
#include "motor/MotorController.h"
#include "mqtt/MQTTManager.h"
#include "ota/OTAUpdater.h"
#include "config/DeviceConfig.h"
#include "../include/secrets.h"

#include <WiFiClientSecureBearSSL.h>

#include "certs/ota_signing_key.h"


// Application components.
WiFiManager wifiManager;
MotorController motorController;
MQTTManager mqttManager;
OTAUpdater otaUpdater;
DeviceConfig deviceConfig;

// OTA firmware signature verification.
BearSSL::PublicKey otaSigningPublicKey(
    OTA_SIGNING_PUBLIC_KEY
);

BearSSL::HashSHA256 otaFirmwareHash;

BearSSL::SigningVerifier otaSignatureVerifier(
    &otaSigningPublicKey
);


// Track the last reported motor state.
bool lastMotorState = false;

// Track MQTT connection transitions.
bool lastMqttConnected = false;

// Pending OTA request.
// Retained for the next stage when firmware installation is implemented.
OTAUpdater::CommandResult pendingOTARequest = {};

bool otaRequestPending = false;

bool otaRequestScheduled = false;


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


// Handle incoming motor commands.
void handleMotorCommand(
    byte* payload,
    unsigned int length
) {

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


// Handle incoming OTA commands.
void handleOTACommand(
    byte* payload,
    unsigned int length
) {

    Logger::info("Received OTA command");

    // Allow only one OTA request at a time.
    if (otaRequestPending || otaRequestScheduled) {

        Logger::warning("Another OTA request is already pending");

        mqttManager.publishFirmwareStatus(
            "BUSY",
            nullptr,
            "Another OTA request is already pending"
        );

        return;
    }

    const OTAUpdater::CommandResult result =
        otaUpdater.validateCommand(payload, length);

    if (!result.accepted) {

        Logger::warning(result.message);

        mqttManager.publishFirmwareStatus(
            result.status,
            result.targetVersion,
            result.message
        );

        Logger::warning("OTA command rejected");

        return;
    }

    // Store the validated OTA request for execution from loop().
    pendingOTARequest = result;

    // Enable the motor safety lock immediately.
    motorController.setOTALock(true);

    // Schedule OTA processing.
    otaRequestPending = true;

    Logger::info("OTA request accepted and scheduled");

    mqttManager.publishFirmwareStatus(
        "SCHEDULED",
        pendingOTARequest.targetVersion,
        "OTA request accepted; waiting for OTA execution"
    );
}

// Route incoming MQTT messages by topic.
void onMqttMessage(
    char* topic,
    byte* payload,
    unsigned int length
) {

    if (
        strcmp(
            topic,
            AppConfig::MQTT_TOPIC_MOTOR_COMMAND
        ) == 0
    ) {

        handleMotorCommand(payload, length);

        return;
    }

    if (
        strcmp(
            topic,
            AppConfig::MQTT_TOPIC_OTA_COMMAND
        ) == 0
    ) {

        handleOTACommand(payload, length);

        return;
    }

    Logger::warning("Unknown MQTT topic");
}

bool initializeDeviceConfiguration() {

    if (!deviceConfig.begin()) {

        Logger::error("Device configuration initialization failed");

        return false;
    }

    if (deviceConfig.hasValidConfig()) {

        Logger::info("Using saved device configuration");

        return true;
    }

    Logger::warning(
        "No saved configuration found; migrating existing credentials"
    );

    DeviceSettings initialSettings = {};

    strlcpy(
        initialSettings.wifiSSID,
        WIFI_SSID,
        sizeof(initialSettings.wifiSSID)
    );

    strlcpy(
        initialSettings.wifiPassword,
        WIFI_PASSWORD,
        sizeof(initialSettings.wifiPassword)
    );

    strlcpy(
        initialSettings.mqttBrokerHost,
        MQTT_BROKER_HOST,
        sizeof(initialSettings.mqttBrokerHost)
    );

    initialSettings.mqttBrokerPort = MQTT_BROKER_PORT;

    strlcpy(
        initialSettings.mqttUsername,
        MQTT_USERNAME,
        sizeof(initialSettings.mqttUsername)
    );

    strlcpy(
        initialSettings.mqttPassword,
        MQTT_PASSWORD,
        sizeof(initialSettings.mqttPassword)
    );

    if (!deviceConfig.save(initialSettings)) {

        Logger::error("Failed to migrate device configuration");

        return false;
    }

    Logger::info("Existing credentials migrated to LittleFS");

    return true;
}

// Process a previously validated OTA request.

void processPendingOTARequest() {

    if (!otaRequestPending) {
        return;
    }

    otaRequestPending = false;
    otaRequestScheduled = true;

    Logger::info("Starting OTA release verification");

    char errorMessage[128] = {};

    const bool verified = otaUpdater.verifyReleaseAssets(
        pendingOTARequest.firmwareUrl,
        pendingOTARequest.checksumUrl,
        errorMessage,
        sizeof(errorMessage)
    );

    if (verified) {

        Logger::info(errorMessage);

        mqttManager.publishFirmwareStatus(
            "VERIFIED",
            pendingOTARequest.targetVersion,
            errorMessage
        );

    } else {

        Logger::error(errorMessage);

        mqttManager.publishFirmwareStatus(
            "FAILED",
            pendingOTARequest.targetVersion,
            errorMessage
        );
    }

    otaRequestScheduled = false;

    // This stage verifies assets only; no firmware is installed.
    motorController.setOTALock(false);

    Logger::info("OTA release verification completed");
}

void setup() {

    Logger::begin(AppConfig::SERIAL_BAUD_RATE);

    // Require valid cryptographic signatures for firmware updates.
    Update.installSignature(
        &otaFirmwareHash,
        &otaSignatureVerifier
    );

    Logger::info("OTA signature verification initialized");

    Serial.printf(
        "[INFO] Flash chip size: %u bytes\n",
        ESP.getFlashChipRealSize()
    );

    Serial.printf(
        "[INFO] OTA free sketch space: %u bytes\n",
        ESP.getFreeSketchSpace()
    );

    Logger::info("Starting Water Motor Controller");

    Serial.print("[INFO] Firmware Version: ");
    Serial.println(FIRMWARE_VERSION);

    Serial.print("[INFO] Device ID: ");
    Serial.println(DEVICE_ID);


    // Initialize motor controller.
    motorController.begin();


    // Initialize device configuration.
    if (!initializeDeviceConfiguration()) {

        Logger::error(
            "Device configuration unavailable; WiFi will not start"
        );

        return;
    }


    // Initialize Wi-Fi using saved runtime credentials.
    const DeviceSettings& settings = deviceConfig.getSettings();

    if (!wifiManager.begin(
        settings.wifiSSID,
        settings.wifiPassword
    )) {

        Logger::error("WiFi initialization failed");

        return;
    }


    // Register application MQTT callback.
    mqttManager.setMessageCallback(onMqttMessage);


    // Initialize MQTT using saved runtime configuration.
    if (!mqttManager.begin(settings)) {

        Logger::error("MQTT initialization failed");

        return;
    }
}


void loop() {

    // Maintain Wi-Fi connection.
    wifiManager.update();

    // Maintain MQTT connection and process messages.
    mqttManager.update();

    // Process scheduled OTA requests.
    processPendingOTARequest();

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