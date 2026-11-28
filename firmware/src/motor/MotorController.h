
#pragma once

#include <Arduino.h>

class MotorController {

public:

    void begin();

    bool turnOn();

    void turnOff();

    bool turnOnFor(unsigned long durationMs);

    void update();

    bool isRunning() const;

    unsigned long getRemainingRuntime() const;

    // Prevent motor operation while OTA is in progress.
    void setOTALock(bool locked);

private:

    bool _isRunning = false;

    bool _otaLocked = false;

    unsigned long _motorStartTime = 0;

    unsigned long _runtimeLimit = 0;

    void setRelay(bool enabled);

};
