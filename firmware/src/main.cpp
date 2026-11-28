
#include <Arduino.h>
#include <string.h>

#include "config.h"

#include "utils/Logger.h"
#include "wifi/WiFiManager.h"
#include "motor/MotorController.h"
#include "mqtt/MQTTManager.h"


// Application components
WiFiManager wifiManager;
MotorController motorController;
MQTTManager mqttManager;


// Receives messages forwarded by MQTTManager.
void onMqttMessage(
    char* topic,
    byte* payload,
    unsigned int length
) {

    char message[513];

    // Prevent buffer overflow.
    if (length >= sizeof(message)) {

        Logger::warning("MQTT message too large");

        return;
    }

    memcpy(message, payload, length);

    message[length] = '\0';

    Logger::info("Application received MQTT message");

    Logger::info(topic);

    Logger::info(message);

    // Motor command processing will be implemented
    // in the next step.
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


    // Initialize MQTT.
    mqttManager.begin();
}


void loop() {

    wifiManager.update();

    mqttManager.update();

    motorController.update();

    yield();
}
