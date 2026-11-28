
#include "DeviceConfig.h"

#include <LittleFS.h>
#include <ArduinoJson.h>
#include <string.h>

#include "../utils/Logger.h"


namespace {

    constexpr char CONFIG_FILE[] = "/device_config.json";
    constexpr char TEMP_FILE[] = "/device_config.tmp";
    constexpr char BACKUP_FILE[] = "/device_config.bak";


    bool readSettingsFromFile(
        const char* path,
        DeviceSettings& settings
    ) {

        File file = LittleFS.open(path, "r");

        if (!file) {
            return false;
        }

        JsonDocument document;

        DeserializationError error = deserializeJson(
            document,
            file
        );

        file.close();

        if (error) {
            return false;
        }

        const char* wifiSSID = document["wifi_ssid"] | "";
        const char* wifiPassword = document["wifi_password"] | "";

        const char* mqttHost = document["mqtt_host"] | "";
        const char* mqttUsername = document["mqtt_username"] | "";
        const char* mqttPassword = document["mqtt_password"] | "";

        const uint16_t mqttPort = document["mqtt_port"] | 0;

        if (
            strlen(wifiSSID) >= sizeof(settings.wifiSSID) ||
            strlen(wifiPassword) >= sizeof(settings.wifiPassword) ||
            strlen(mqttHost) >= sizeof(settings.mqttBrokerHost) ||
            strlen(mqttUsername) >= sizeof(settings.mqttUsername) ||
            strlen(mqttPassword) >= sizeof(settings.mqttPassword)
        ) {
            return false;
        }

        strlcpy(
            settings.wifiSSID,
            wifiSSID,
            sizeof(settings.wifiSSID)
        );

        strlcpy(
            settings.wifiPassword,
            wifiPassword,
            sizeof(settings.wifiPassword)
        );

        strlcpy(
            settings.mqttBrokerHost,
            mqttHost,
            sizeof(settings.mqttBrokerHost)
        );

        strlcpy(
            settings.mqttUsername,
            mqttUsername,
            sizeof(settings.mqttUsername)
        );

        strlcpy(
            settings.mqttPassword,
            mqttPassword,
            sizeof(settings.mqttPassword)
        );

        settings.mqttBrokerPort = mqttPort;

        return true;
    }

}


bool DeviceConfig::begin() {

    Logger::info("Initializing device configuration...");

    // Prevent automatic formatting if the filesystem cannot mount.
    LittleFSConfig filesystemConfig;
    filesystemConfig.setAutoFormat(false);
    LittleFS.setConfig(filesystemConfig);

    if (!LittleFS.begin()) {

        Logger::error("Failed to mount LittleFS");

        _filesystemReady = false;
        return false;
    }

    _filesystemReady = true;

    Logger::info("LittleFS mounted successfully");

    _configLoaded = load();

    if (_configLoaded) {

        Logger::info("Device configuration loaded successfully");

        return true;
    }

    // Recover the previous configuration if the primary file
    // is missing or invalid.
    if (LittleFS.exists(BACKUP_FILE)) {

        Logger::warning("Attempting configuration backup recovery");

        DeviceSettings backupSettings = {};

        if (
            readSettingsFromFile(BACKUP_FILE, backupSettings) &&
            validate(backupSettings)
        ) {

            _settings = backupSettings;
            _configLoaded = true;

            // Restore the backup as the primary configuration.
            if (LittleFS.exists(CONFIG_FILE)) {
                LittleFS.remove(CONFIG_FILE);
            }

            if (LittleFS.rename(BACKUP_FILE, CONFIG_FILE)) {

                Logger::info("Configuration backup restored");

            } else {

                Logger::warning(
                    "Backup loaded but could not restore primary file"
                );
            }

            return true;
        }

        Logger::error("Configuration backup is invalid");
    }

    Logger::warning("Device configuration not found or invalid");

    return true;
}


bool DeviceConfig::load() {

    if (!_filesystemReady) {
        return false;
    }

    if (!LittleFS.exists(CONFIG_FILE)) {
        return false;
    }

    DeviceSettings loadedSettings = {};

    if (!readSettingsFromFile(CONFIG_FILE, loadedSettings)) {

        Logger::error("Failed to read device configuration");

        return false;
    }

    if (!validate(loadedSettings)) {

        Logger::error("Device configuration validation failed");

        return false;
    }

    _settings = loadedSettings;

    return true;
}


bool DeviceConfig::save(const DeviceSettings& settings) {

    if (!_filesystemReady) {

        Logger::error("Cannot save configuration: LittleFS is unavailable");

        return false;
    }

    if (!validate(settings)) {

        Logger::error("Cannot save invalid device configuration");

        return false;
    }

    JsonDocument document;

    document["wifi_ssid"] = settings.wifiSSID;
    document["wifi_password"] = settings.wifiPassword;

    document["mqtt_host"] = settings.mqttBrokerHost;
    document["mqtt_port"] = settings.mqttBrokerPort;

    document["mqtt_username"] = settings.mqttUsername;
    document["mqtt_password"] = settings.mqttPassword;


    // Write the new configuration to a temporary file.
    File file = LittleFS.open(TEMP_FILE, "w");

    if (!file) {

        Logger::error("Failed to create temporary configuration file");

        return false;
    }

    const size_t expectedBytes = measureJson(document);

    const size_t bytesWritten = serializeJson(
        document,
        file
    );

    file.flush();
    file.close();

    if (
        expectedBytes == 0 ||
        bytesWritten != expectedBytes
    ) {

        LittleFS.remove(TEMP_FILE);

        Logger::error("Incomplete configuration write");

        return false;
    }


    // Verify the temporary file before replacing anything.
    DeviceSettings verifiedSettings = {};

    if (
        !readSettingsFromFile(TEMP_FILE, verifiedSettings) ||
        !validate(verifiedSettings)
    ) {

        LittleFS.remove(TEMP_FILE);

        Logger::error("Temporary configuration verification failed");

        return false;
    }


    // Preserve the existing configuration as a backup.
    if (LittleFS.exists(CONFIG_FILE)) {

        // Remove an older backup only after the new temporary
        // configuration has been verified.
        if (LittleFS.exists(BACKUP_FILE)) {

            if (!LittleFS.remove(BACKUP_FILE)) {

                LittleFS.remove(TEMP_FILE);

                Logger::error("Failed to remove old configuration backup");

                return false;
            }
        }

        if (!LittleFS.rename(CONFIG_FILE, BACKUP_FILE)) {

            LittleFS.remove(TEMP_FILE);

            Logger::error("Failed to preserve previous configuration");

            return false;
        }
    }


    // Install the new configuration.
    if (!LittleFS.rename(TEMP_FILE, CONFIG_FILE)) {

        Logger::error("Failed to install new configuration");

        // Restore the previous configuration if available.
        if (LittleFS.exists(BACKUP_FILE)) {

            LittleFS.rename(BACKUP_FILE, CONFIG_FILE);
        }

        return false;
    }


    // Update in-memory settings only after successful installation.
    _settings = verifiedSettings;
    _configLoaded = true;

    Logger::info("Device configuration saved successfully");

    return true;
}


bool DeviceConfig::hasValidConfig() const {

    return _configLoaded;
}


const DeviceSettings& DeviceConfig::getSettings() const {

    return _settings;
}


bool DeviceConfig::validate(const DeviceSettings& settings) const {

    // Ensure all fixed-size strings are null-terminated.
    if (
        memchr(settings.wifiSSID, '\0', sizeof(settings.wifiSSID)) == nullptr ||
        memchr(settings.wifiPassword, '\0', sizeof(settings.wifiPassword)) == nullptr ||
        memchr(settings.mqttBrokerHost, '\0', sizeof(settings.mqttBrokerHost)) == nullptr ||
        memchr(settings.mqttUsername, '\0', sizeof(settings.mqttUsername)) == nullptr ||
        memchr(settings.mqttPassword, '\0', sizeof(settings.mqttPassword)) == nullptr
    ) {
        return false;
    }

    if (
        settings.wifiSSID[0] == '\0' ||
        settings.mqttBrokerHost[0] == '\0' ||
        settings.mqttBrokerPort == 0 ||
        settings.mqttUsername[0] == '\0'
    ) {
        return false;
    }

    return true;
}
