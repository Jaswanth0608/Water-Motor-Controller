#include "mqtt_manager.h"

#include <ESP8266WiFi.h>
#include <time.h>

#include <new>
#include <stdio.h>
#include <string.h>

#include "config.h"

namespace {

bool isPlaceholder(const char* value, const char* placeholder) {
  return value == nullptr || value[0] == '\0' || strcmp(value, placeholder) == 0;
}

bool isValidDeviceId(const char* deviceId) {
  if (deviceId == nullptr || deviceId[0] == '\0') {
    return false;
  }

  for (const char* character = deviceId; *character != '\0'; ++character) {
    const bool isAlphaNumeric = (*character >= 'a' && *character <= 'z') ||
                                (*character >= 'A' && *character <= 'Z') ||
                                (*character >= '0' && *character <= '9');
    if (!isAlphaNumeric && *character != '-' && *character != '_') {
      return false;
    }
  }
  return true;
}

}  // namespace

MqttManager::MqttManager(const char* broker, uint16_t port, const char* username,
                         const char* password, const char* deviceId,
                         const char* rootCaCertificate)
    : broker_(broker),
      port_(port),
      username_(username),
      password_(password),
      deviceId_(deviceId),
      rootCaCertificate_(rootCaCertificate),
      mqttClient_(secureClient_),
      trustAnchors_(nullptr),
      statusTopic_{},
      availabilityTopic_{},
      lastConnectAttemptMs_(0),
      configurationValid_(false),
      timeSyncStarted_(false),
      timeSyncWaitLogged_(false) {}

MqttManager::~MqttManager() {
  mqttClient_.disconnect();
  secureClient_.stop();
  delete trustAnchors_;
}

void MqttManager::begin() {
  mqttClient_.setServer(broker_, port_);
  mqttClient_.setKeepAlive(30);
  mqttClient_.setSocketTimeout(5);

  if (!isConfigurationValid()) {
    Serial.println("MQTT is not configured. Set broker, credentials, device ID, and TLS CA certificate.");
    return;
  }

  trustAnchors_ = new (std::nothrow) BearSSL::X509List(rootCaCertificate_);
  if (trustAnchors_ == nullptr || trustAnchors_->getCount() == 0) {
    delete trustAnchors_;
    trustAnchors_ = nullptr;
    Serial.println("MQTT TLS CA certificate could not be loaded. MQTT is disabled.");
    return;
  }

  secureClient_.setTrustAnchors(trustAnchors_);

  if (!buildTopics()) {
    Serial.println("MQTT topic construction failed. MQTT is disabled.");
    return;
  }

  if (!mqttClient_.setBufferSize(256)) {
    Serial.println("Unable to allocate the MQTT packet buffer. MQTT is disabled.");
    return;
  }

  configurationValid_ = true;
}

void MqttManager::loop(bool wifiConnected) {
  if (!configurationValid_) {
    return;
  }

  if (!wifiConnected) {
    if (mqttClient_.connected()) {
      mqttClient_.disconnect();
    }
    return;
  }

  if (!timeSyncStarted_) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    timeSyncStarted_ = true;
  }

  if (!hasValidTime()) {
    if (!timeSyncWaitLogged_) {
      Serial.println("Waiting for NTP time before validating the MQTT TLS certificate.");
      timeSyncWaitLogged_ = true;
    }
    return;
  }

  timeSyncWaitLogged_ = false;
  if (mqttClient_.connected()) {
    mqttClient_.loop();
    return;
  }

  if (millis() - lastConnectAttemptMs_ < swc::kMqttReconnectIntervalMs) {
    return;
  }

  connect();
}

bool MqttManager::isConnected() {
  return mqttClient_.connected();
}

bool MqttManager::publishStatus(bool motorEnabled, uint32_t freeHeap) {
  if (!mqttClient_.connected()) {
    return false;
  }

  char payload[128];
  const time_t currentTime = time(nullptr);
  const int payloadLength = snprintf(
      payload, sizeof(payload),
      "{\"motor\":\"%s\",\"wifi\":\"connected\",\"uptime_ms\":%lu,"
      "\"free_heap\":%lu,\"timestamp\":%lu}",
      motorEnabled ? "on" : "off",
      static_cast<unsigned long>(millis()),
      static_cast<unsigned long>(freeHeap),
      static_cast<unsigned long>(currentTime));

  if (payloadLength < 0 || static_cast<size_t>(payloadLength) >= sizeof(payload)) {
    Serial.println("MQTT status payload exceeds the configured buffer.");
    return false;
  }

  if (!mqttClient_.publish(statusTopic_, payload, true)) {
    Serial.println("Failed to publish MQTT device status.");
    return false;
  }

  return true;
}

bool MqttManager::isConfigurationValid() const {
  const bool brokerConfigured = !isPlaceholder(broker_, "YOUR_MQTT_BROKER");
  const bool usernameConfigured = !isPlaceholder(username_, "YOUR_MQTT_USERNAME");
  const bool passwordConfigured = !isPlaceholder(password_, "YOUR_MQTT_PASSWORD");
  const bool certificateConfigured =
      rootCaCertificate_ != nullptr &&
      strstr(rootCaCertificate_, "-----BEGIN CERTIFICATE-----") != nullptr;

  if (!brokerConfigured || !usernameConfigured || !passwordConfigured ||
      !certificateConfigured || !isValidDeviceId(deviceId_)) {
    return false;
  }

  return true;
}

bool MqttManager::buildTopics() {
  const int statusLength =
      snprintf(statusTopic_, sizeof(statusTopic_), "swc/%s/status", deviceId_);
  const int availabilityLength = snprintf(
      availabilityTopic_, sizeof(availabilityTopic_), "swc/%s/availability",
      deviceId_);

  return statusLength > 0 &&
         static_cast<size_t>(statusLength) < sizeof(statusTopic_) &&
         availabilityLength > 0 &&
         static_cast<size_t>(availabilityLength) < sizeof(availabilityTopic_);
}

bool MqttManager::hasValidTime() const {
  return time(nullptr) >= swc::kValidTimeEpochSeconds;
}

void MqttManager::connect() {
  lastConnectAttemptMs_ = millis();
  Serial.println("Connecting to MQTT broker over TLS...");

  const bool connected = mqttClient_.connect(
      deviceId_, username_, password_, availabilityTopic_, 1, true, "offline");
  if (!connected) {
    Serial.print("MQTT connection failed. Client state: ");
    Serial.println(mqttClient_.state());
    return;
  }

  if (!mqttClient_.publish(availabilityTopic_, "online", true)) {
    Serial.println("Failed to publish MQTT availability.");
    mqttClient_.disconnect();
    return;
  }

  Serial.println("MQTT connected; device availability is online.");
}
