#include <Arduino.h>

#include "config.h"
#include "motor_controller.h"
#include "secrets.h"
#include "wifi_manager.h"

namespace {

MotorController gMotorController(swc::kMotorOutputPin, swc::kStatusLedPin);
WiFiManager gWiFiManager(WIFI_SSID, WIFI_PASSWORD);
unsigned long gLastStatusMs = 0;

void publishStatus() {
  Serial.print("Motor state: ");
  Serial.println(gMotorController.isEnabled() ? "ON" : "OFF");
  Serial.print("Free heap: ");
  Serial.println(ESP.getFreeHeap());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(100);

  gMotorController.begin();
  gWiFiManager.begin();

  Serial.println("Smart Water Controller booting...");
  Serial.println("Motor output is forced OFF until a valid command is received.");

  gWiFiManager.connect();
  gLastStatusMs = millis();
}

void loop() {
  if (!gWiFiManager.isConnected()) {
    gWiFiManager.connect();
  }

  if (millis() - gLastStatusMs >= swc::kStatusPublishIntervalMs) {
    publishStatus();
    gLastStatusMs = millis();
  }

  delay(100);
}
