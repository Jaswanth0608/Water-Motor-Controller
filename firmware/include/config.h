#pragma once

#include <Arduino.h>

namespace swc {

constexpr uint8_t kMotorOutputPin = LED_BUILTIN;
constexpr uint8_t kStatusLedPin = LED_BUILTIN;
constexpr unsigned long kWifiConnectTimeoutMs = 20000UL;
constexpr unsigned long kStatusPublishIntervalMs = 30000UL;
constexpr unsigned long kMaxRuntimeMs = 30UL * 60UL * 1000UL;
constexpr bool kMotorDefaultOffAtBoot = true;

}  // namespace swc
