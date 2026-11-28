#include "MotorController.h"

#include "../utils/Logger.h"
#include "../../include/config.h"

void MotorController::begin() {

    Logger::info("Initializing Motor Controller...");

    // Configure relay to its safe OFF state
    digitalWrite(
        AppConfig::MOTOR_RELAY_PIN,
        AppConfig::RELAY_ACTIVE_LOW ? HIGH : LOW
    );

    pinMode(
        AppConfig::MOTOR_RELAY_PIN,
        OUTPUT
    );

    _isRunning = false;

    _motorStartTime = 0;

    _runtimeLimit = 0;

    Logger::info("Motor Controller initialized");

    Logger::info("Motor state: OFF");
}


bool MotorController::turnOn() {

    if (_otaLocked) {

        Logger::warning("Motor operation blocked during OTA");

        return false;
    }

    if (_isRunning) {

        Logger::warning("Motor is already running");

        return false;
    }

    Logger::info("Turning motor ON");

    setRelay(true);

    _isRunning = true;

    _motorStartTime = millis();

    _runtimeLimit = AppConfig::MOTOR_MAX_RUNTIME_MS;

    Logger::info("Motor turned ON successfully");

    return true;
}


void MotorController::turnOff() {

    if (!_isRunning) {

        Logger::warning("Motor is already OFF");

        return;
    }

    Logger::info("Turning motor OFF");

    setRelay(false);

    _isRunning = false;

    _motorStartTime = 0;

    _runtimeLimit = 0;

    Logger::info("Motor turned OFF successfully");
}


bool MotorController::turnOnFor(unsigned long durationMs) {

    if (_otaLocked) {

        Logger::warning("Motor operation blocked during OTA");

        return false;
    }

    if (durationMs == 0) {

        Logger::error("Invalid motor runtime");

        return false;
    }

    if (durationMs > AppConfig::MOTOR_MAX_RUNTIME_MS) {

        Logger::warning(
            "Requested runtime exceeds maximum allowed runtime"
        );

        return false;
    }

    if (_isRunning) {

        Logger::warning("Motor is already running");

        return false;
    }

    if (!turnOn()) {

        return false;
    }

    _runtimeLimit = durationMs;

    Logger::info("Motor timer configured");

    return true;
}


void MotorController::update() {

    if (!_isRunning) {
        return;
    }

    unsigned long elapsedTime =
        millis() - _motorStartTime;

    if (elapsedTime >= _runtimeLimit) {

        Logger::warning("Motor runtime limit reached");

        turnOff();
    }
}


bool MotorController::isRunning() const {

    return _isRunning;
}


unsigned long MotorController::getRemainingRuntime() const {

    if (!_isRunning) {
        return 0;
    }

    unsigned long elapsedTime =
        millis() - _motorStartTime;

    if (elapsedTime >= _runtimeLimit) {
        return 0;
    }

    return _runtimeLimit - elapsedTime;
}


void MotorController::setRelay(bool enabled) {

    bool relayState;

    if (AppConfig::RELAY_ACTIVE_LOW) {

        relayState = !enabled;

    } else {

        relayState = enabled;
    }

    digitalWrite(
        AppConfig::MOTOR_RELAY_PIN,
        relayState ? HIGH : LOW
    );
}

void MotorController::setOTALock(bool locked) {

    _otaLocked = locked;

    if (_otaLocked) {

        Logger::warning("OTA lock enabled; turning motor OFF");

        turnOff();
    }

    Logger::info(
        _otaLocked
            ? "Motor OTA lock enabled"
            : "Motor OTA lock disabled"
    );
}