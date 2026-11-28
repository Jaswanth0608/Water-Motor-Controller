
#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClientSecureBearSSL.h>

class MQTTManager {
public:
    using MessageHandler = void (*)(
        char* topic,
        byte* payload,
        unsigned int length
    );

    void begin();
    void update();

    bool isConnected();

    void setMessageCallback(MessageHandler callback);

    bool publishMotorState(
        bool isRunning,
        unsigned long remainingRuntimeMs
    );

    bool publishDeviceState(
        bool wifiConnected,
        bool mqttConnected,
        const char* localIp,
        bool motorRunning
    );

    bool publishFirmwareStatus(
        const char* status,
        const char* targetVersion,
        const char* message
    );

private:
    BearSSL::WiFiClientSecure secureClient;
    PubSubClient mqttClient;

    MessageHandler messageHandler = nullptr;

    unsigned long lastReconnectAttempt = 0;

    bool timeSynchronized = false;

    bool synchronizeTime();
    bool connect();

    void handleMessage(
        char* topic,
        byte* payload,
        unsigned int length
    );

    static void messageCallback(
        char* topic,
        byte* payload,
        unsigned int length
    );
};
