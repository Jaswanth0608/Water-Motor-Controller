#pragma once

#include "version.h"

// Application configuration
namespace AppConfig {

    // Serial configuration
    constexpr unsigned long SERIAL_BAUD_RATE = 115200;

    // WiFi configuration
    constexpr unsigned long WIFI_RECONNECT_INTERVAL = 10000;
    constexpr unsigned long WIFI_CONNECT_TIMEOUT = 20000;

    // Hardware configuration
    constexpr uint8_t MOTOR_RELAY_PIN = LED_BUILTIN; // Pin for controlling the water motor relay. Actual pin D1.

    // Relay configuration
    constexpr bool RELAY_ACTIVE_LOW = true;

    // Motor protection
    constexpr unsigned long MOTOR_MAX_RUNTIME_MS =
        45UL * 60UL * 1000UL;
    
    constexpr unsigned long MQTT_RECONNECT_INTERVAL = 5000;

    constexpr char MQTT_TOPIC_MOTOR_COMMAND[] =
        "water-controller/" DEVICE_ID "/command/motor";

    constexpr char MQTT_TOPIC_OTA_COMMAND[] =
        "water-controller/" DEVICE_ID "/command/ota";

    constexpr char MQTT_TOPIC_MOTOR_STATE[] =
        "water-controller/" DEVICE_ID "/state/motor";

    constexpr char MQTT_TOPIC_DEVICE_STATE[] =
        "water-controller/" DEVICE_ID "/state/device";

    constexpr char MQTT_TOPIC_FIRMWARE_STATE[] =
        "water-controller/" DEVICE_ID "/state/firmware";

    constexpr char MQTT_TOPIC_AVAILABILITY[] =
        "water-controller/" DEVICE_ID "/availability";
}
