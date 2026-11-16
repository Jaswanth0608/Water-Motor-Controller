#include <Arduino.h>

#include "config.h"
#include "utils/Logger.h"
#include "wifi/WiFiManager.h"

WiFiManager wifiManager;


void setup() {

    // Initialize serial logging
    Logger::begin(AppConfig::SERIAL_BAUD_RATE);

    Logger::info("Starting Water Motor Controller");

    Serial.print("[INFO] Firmware Version: ");
    Serial.println(FIRMWARE_VERSION);

    Serial.print("[INFO] Device ID: ");
    Serial.println(DEVICE_ID);

    // Initialize WiFi
    wifiManager.begin();
}


void loop() {

    // Maintain WiFi connection
    wifiManager.update();

    // Allow ESP8266 background tasks to execute
    yield();
}
