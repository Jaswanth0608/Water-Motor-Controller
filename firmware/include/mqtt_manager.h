#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClientSecureBearSSL.h>

class MqttManager {
 public:
  MqttManager(const char* broker, uint16_t port, const char* username,
              const char* password, const char* deviceId,
              const char* rootCaCertificate);
  ~MqttManager();

  void begin();
  void loop(bool wifiConnected);
  bool isConnected();
  bool publishStatus(bool motorEnabled, uint32_t freeHeap);

 private:
  bool isConfigurationValid() const;
  bool buildTopics();
  bool hasValidTime() const;
  void connect();

  const char* broker_;
  uint16_t port_;
  const char* username_;
  const char* password_;
  const char* deviceId_;
  const char* rootCaCertificate_;

  BearSSL::WiFiClientSecure secureClient_;
  PubSubClient mqttClient_;
  BearSSL::X509List* trustAnchors_;

  char statusTopic_[128];
  char availabilityTopic_[128];
  unsigned long lastConnectAttemptMs_;
  bool configurationValid_;
  bool timeSyncStarted_;
  bool timeSyncWaitLogged_;
};
