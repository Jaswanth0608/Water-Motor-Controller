#include <Arduino.h>

#include "config.h"
#include "utils/Logger.h"
#include "wifi/WiFiManager.h"
#include "motor/MotorController.h"

WiFiManager wifiManager;

MotorController motorController;


void setup() {

    Logger::begin(AppConfig::SERIAL_BAUD_RATE);

    Logger::info("Starting Water Motor Controller");

    Serial.print("[INFO] Firmware Version: ");
    Serial.println(FIRMWARE_VERSION);

    Serial.print("[INFO] Device ID: ");
    Serial.println(DEVICE_ID);

    // Initialize motor before network services
    motorController.begin();

    // Initialize WiFi
    wifiManager.begin();
}


void loop() {

    // Maintain WiFi connection
    wifiManager.update();

    // Maintain motor timer
    motorController.update();

    // Allow ESP8266 background tasks
    yield();
}