
#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>

class WiFiManager {

public:

    void begin();

    void update();

    bool isConnected() const;

    IPAddress getLocalIP() const;

private:

    void connect();

    bool _connectionInProgress = false;
    bool _wasConnected = false;

    unsigned long _lastConnectionAttempt = 0;
    unsigned long _connectionStartTime = 0;

};
