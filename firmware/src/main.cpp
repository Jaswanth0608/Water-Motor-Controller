#include <Arduino.h>

#include "config.h"
#include "motor_controller.h"
#include "mqtt_manager.h"
#include "secrets.h"
#include "wifi_manager.h"

namespace {

MotorController gMotorController(swc::kMotorOutputPin, swc::kStatusLedPin);
WiFiManager gWiFiManager(WIFI_SSID, WIFI_PASSWORD);
MqttManager gMqttManager(MQTT_BROKER, MQTT_PORT, MQTT_USERNAME, MQTT_PASSWORD,
                         MQTT_DEVICE_ID, MQTT_ROOT_CA_CERT);
unsigned long gLastStatusPublishMs = 0;
bool gWasMqttConnected = false;

void publishStatus() {
  gMqttManager.publishStatus(gMotorController.isEnabled(), ESP.getFreeHeap());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(100);

  gMotorController.begin();
  gWiFiManager.begin();
  gMqttManager.begin();

  Serial.println("Smart Water Controller booting...");
  Serial.println("Motor output is forced OFF until a valid command is received.");

  gWiFiManager.connect();
  gLastStatusPublishMs = millis();
}

void loop() {
  if (!gWiFiManager.isConnected()) {
    gWiFiManager.connect();
  }

  gMqttManager.loop(gWiFiManager.isConnected());

  const bool mqttConnected = gMqttManager.isConnected();
  const bool statusIntervalElapsed =
      millis() - gLastStatusPublishMs >= swc::kStatusPublishIntervalMs;
  if (mqttConnected && (!gWasMqttConnected || statusIntervalElapsed)) {
    publishStatus();
    gLastStatusPublishMs = millis();
  }
  gWasMqttConnected = mqttConnected;

  delay(100);
}
