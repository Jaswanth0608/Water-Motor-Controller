#pragma once

#include <Arduino.h>

class WiFiManager {
 public:
  WiFiManager(const char* ssid, const char* password);

  void begin();
  bool connect();
  bool isConnected() const;
  void printConnectionInfo() const;

 private:
  const char* ssid_;
  const char* password_;
};
