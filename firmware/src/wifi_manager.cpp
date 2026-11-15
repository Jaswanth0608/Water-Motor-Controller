#include <ESP8266WiFi.h>

#include "wifi_manager.h"
#include "config.h"

WiFiManager::WiFiManager(const char* ssid, const char* password)
    : ssid_(ssid), password_(password) {}

void WiFiManager::begin() {
  WiFi.mode(WIFI_STA);
}

bool WiFiManager::connect() {
  if (isConnected()) {
    return true;
  }

  WiFi.begin(ssid_, password_);
  Serial.print("Connecting to Wi-Fi");
  unsigned long startedAt = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startedAt < swc::kWifiConnectTimeoutMs) {
    delay(250);
    Serial.print(".");
  }

  if (isConnected()) {
    Serial.println();
    printConnectionInfo();
    return true;
  }

  Serial.println();
  Serial.println("Wi-Fi connection failed. Device will retry in loop().");
  return false;
}

bool WiFiManager::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

void WiFiManager::printConnectionInfo() const {
  Serial.print("Wi-Fi connected: ");
  Serial.println(WiFi.localIP());
}
