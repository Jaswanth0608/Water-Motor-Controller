#pragma once

#include <Arduino.h>

namespace swc {

constexpr uint8_t kMotorOutputPin = LED_BUILTIN;
constexpr uint8_t kStatusLedPin = LED_BUILTIN;
constexpr unsigned long kWifiConnectTimeoutMs = 20000UL;
constexpr unsigned long kStatusPublishIntervalMs = 30000UL;
constexpr unsigned long kMqttReconnectIntervalMs = 5000UL;
constexpr unsigned long kMaxRuntimeMs = 30UL * 60UL * 1000UL;
constexpr time_t kValidTimeEpochSeconds = 1700000000;
constexpr bool kMotorDefaultOffAtBoot = true;

}  // namespace swc
