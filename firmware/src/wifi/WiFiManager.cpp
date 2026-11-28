
#include "WiFiManager.h"

#include <string.h>

#include "../../include/config.h"
#include "../utils/Logger.h"


bool WiFiManager::begin(
    const char* ssid,
    const char* password
) {

    Logger::info("Initializing WiFi...");

    if (
        ssid == nullptr ||
        password == nullptr ||
        ssid[0] == '\0' ||
        strlen(ssid) >= sizeof(_ssid) ||
        strlen(password) >= sizeof(_password)
    ) {

        Logger::error("Invalid WiFi credentials");

        return false;
    }

    strlcpy(_ssid, ssid, sizeof(_ssid));
    strlcpy(_password, password, sizeof(_password));

    _credentialsAvailable = true;

    WiFi.mode(WIFI_STA);

    // Avoid unnecessary flash writes.
    WiFi.persistent(false);

    // Enable automatic reconnect support.
    WiFi.setAutoReconnect(true);

    connect();

    return true;
}


void WiFiManager::connect() {

    if (!_credentialsAvailable) {
        return;
    }

    Logger::info("Connecting to WiFi...");

    WiFi.begin(_ssid, _password);

    _connectionInProgress = true;

    _connectionStartTime = millis();
    _lastConnectionAttempt = millis();
}


void WiFiManager::update() {

    if (!_credentialsAvailable) {
        return;
    }

    unsigned long currentTime = millis();

    bool connected = isConnected();

    // Handle successful connection.
    if (connected) {

        if (!_wasConnected) {

            _wasConnected = true;
            _connectionInProgress = false;

            Logger::info("WiFi connected successfully");

            Serial.print("[INFO] IP Address: ");
            Serial.println(WiFi.localIP());

            Serial.print("[INFO] Signal Strength: ");
            Serial.print(WiFi.RSSI());
            Serial.println(" dBm");
        }

        return;
    }

    // Detect disconnection.
    if (_wasConnected) {

        _wasConnected = false;

        Logger::warning("WiFi connection lost");

        _connectionInProgress = false;
        _lastConnectionAttempt = currentTime;
    }

    // Handle connection timeout.
    if (_connectionInProgress) {

        if (
            currentTime - _connectionStartTime >=
            AppConfig::WIFI_CONNECT_TIMEOUT
        ) {

            Logger::warning("WiFi connection timeout");

            WiFi.disconnect();

            _connectionInProgress = false;
            _lastConnectionAttempt = currentTime;
        }

        return;
    }

    // Retry connection periodically.
    if (
        currentTime - _lastConnectionAttempt >=
        AppConfig::WIFI_RECONNECT_INTERVAL
    ) {

        Logger::info("Retrying WiFi connection...");

        connect();
    }
}


bool WiFiManager::isConnected() const {

    return WiFi.status() == WL_CONNECTED;
}


IPAddress WiFiManager::getLocalIP() const {

    return WiFi.localIP();
}
