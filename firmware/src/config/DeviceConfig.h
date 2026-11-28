#pragma once

#include <Arduino.h>

struct DeviceSettings {
    char wifiSSID[33] = {};
    char wifiPassword[65] = {};

    char mqttBrokerHost[128] = {};
    uint16_t mqttBrokerPort = 8883;

    char mqttUsername[65] = {};
    char mqttPassword[129] = {};
};

class DeviceConfig {

public:
    bool begin();

    bool hasValidConfig() const;

    const DeviceSettings& getSettings() const;

    bool save(const DeviceSettings& settings);

private:
    DeviceSettings _settings = {};

    bool _filesystemReady = false;
    bool _configLoaded = false;

    bool load();
    bool validate(const DeviceSettings& settings) const;
};
