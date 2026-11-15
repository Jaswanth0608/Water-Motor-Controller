#include "motor_controller.h"

MotorController::MotorController(uint8_t outputPin, uint8_t statusPin)
    : outputPin_(outputPin), statusPin_(statusPin), enabled_(false) {}

void MotorController::begin() {
  pinMode(outputPin_, OUTPUT);
  pinMode(statusPin_, OUTPUT);

  digitalWrite(statusPin_, HIGH);
  setState(false);
}

void MotorController::setState(bool enabled) {
  enabled_ = enabled;
  digitalWrite(outputPin_, enabled ? LOW : HIGH);
  digitalWrite(statusPin_, enabled ? LOW : HIGH);
}

bool MotorController::isEnabled() const {
  return enabled_;
}

void MotorController::setStatusIndicator(bool enabled) {
  digitalWrite(statusPin_, enabled ? LOW : HIGH);
}
