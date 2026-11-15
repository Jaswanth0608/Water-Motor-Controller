#pragma once

#include <Arduino.h>

class MotorController {
 public:
  MotorController(uint8_t outputPin, uint8_t statusPin);

  void begin();
  void setState(bool enabled);
  bool isEnabled() const;
  void setStatusIndicator(bool enabled);

 private:
  uint8_t outputPin_;
  uint8_t statusPin_;
  bool enabled_;
};
