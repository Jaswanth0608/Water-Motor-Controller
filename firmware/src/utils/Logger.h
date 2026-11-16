#pragma once

#include <Arduino.h>

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class Logger {
public:
    static void begin(unsigned long baudRate);

    static void debug(const char* message);
    static void info(const char* message);
    static void warning(const char* message);
    static void error(const char* message);

private:
    static void log(LogLevel level, const char* message);
};
