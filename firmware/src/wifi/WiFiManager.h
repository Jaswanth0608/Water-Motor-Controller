
#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>

class WiFiManager {

public:

    bool begin(
        const char* ssid,
        const char* password
    );

    void update();

    bool isConnected() const;

    IPAddress getLocalIP() const;

private:

    void connect();

    char _ssid[33] = {};
    char _password[65] = {};

    bool _credentialsAvailable = false;
    bool _connectionInProgress = false;
    bool _wasConnected = false;

    unsigned long _lastConnectionAttempt = 0;
    unsigned long _connectionStartTime = 0;

};
