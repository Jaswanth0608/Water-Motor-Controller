# Smart Water Controller Firmware

This folder contains the ESP8266 firmware project for the smart water controller.

## Design goals

- Keep the motor output safely OFF at startup.
- Use the built-in LED as a simulated actuator until final switching hardware is chosen.
- Maintain modular firmware structure for commands, timing, and scheduling.
- Provide a secure configuration template without committing credentials.

## Development workflow

1. Copy `include/secrets.example.h` to `include/secrets.h`.
2. Update the Wi-Fi credentials.
3. Build and upload from PlatformIO.
4. Use the serial monitor to confirm the device boots cleanly.

## Safety reminder

The ESP8266 GPIO pins must never directly drive the motor. This project uses the onboard LED as a temporary placeholder only.
