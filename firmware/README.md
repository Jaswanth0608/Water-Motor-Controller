# Smart Water Controller Firmware

This folder contains the ESP8266 firmware project for the smart water controller.

## Design goals

- Keep the motor output safely OFF at startup.
- Use the built-in LED as a simulated actuator until final switching hardware is chosen.
- Maintain modular firmware structure for commands, timing, and scheduling.
- Provide a secure configuration template without committing credentials.

## Development workflow

1. Copy `include/secrets.example.h` to `include/secrets.h` if you have not
   already created the local file.
2. Set the Wi-Fi and MQTT credentials, a unique device ID, the broker's TLS
   port, and its trusted root CA certificate in `include/secrets.h`.
3. Use a PEM CA certificate in `MQTT_ROOT_CA_CERT`, encoded as a C++ string
   with `\n` at each line break. Do not disable certificate validation.
4. Build and upload from PlatformIO.
5. Use the serial monitor at 115200 baud to check Wi-Fi, NTP, and MQTT
   connection messages.

## MQTT status

When configured, the firmware connects to the broker over TLS after Wi-Fi and
NTP are available. It publishes retained availability to
`swc/<device-id>/availability` and retained JSON status to
`swc/<device-id>/status` at startup/reconnect and every 30 seconds. The
availability topic uses `offline` as the MQTT last will.

The broker must allow this device to publish to those topics. Commands,
Firebase synchronization, and mobile-app integration are not implemented yet.

## Safety reminder

The ESP8266 GPIO pins must never directly drive the motor. This project uses the onboard LED as a temporary placeholder only.
