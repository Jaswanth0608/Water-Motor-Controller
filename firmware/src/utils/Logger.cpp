#include "Logger.h"

void Logger::begin(unsigned long baudRate) {
    Serial.begin(baudRate);
    Serial.println();
    Serial.println("================================");
    Serial.println(" Water Motor Controller");
    Serial.println("================================");
}

void Logger::debug(const char* message) {
    log(LogLevel::DEBUG, message);
}

void Logger::info(const char* message) {
    log(LogLevel::INFO, message);
}

void Logger::warning(const char* message) {
    log(LogLevel::WARNING, message);
}

void Logger::error(const char* message) {
    log(LogLevel::ERROR, message);
}

void Logger::log(LogLevel level, const char* message) {

    const char* prefix = "";

    switch (level) {
        case LogLevel::DEBUG:
            prefix = "[DEBUG]";
            break;

        case LogLevel::INFO:
            prefix = "[INFO]";
            break;

        case LogLevel::WARNING:
            prefix = "[WARNING]";
            break;

        case LogLevel::ERROR:
            prefix = "[ERROR]";
            break;
    }

    Serial.print(prefix);
    Serial.print(" ");
    Serial.println(message);
}
