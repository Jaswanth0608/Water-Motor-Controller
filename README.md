# Smart Water Controller

This repository contains the implementation work for an ESP8266-based smart water motor controller.

The project is being developed in phases so the firmware, mobile app, and cloud integration remain modular, testable, and safe.

## Repository structure

- `diagnostics/` - ESP8266 hardware and connectivity validation utility.
- `firmware/` - PlatformIO firmware project for the controller logic.
- `docs/` - Architecture, implementation plan, and hardware design notes.

## Current milestone

The first milestone creates a safe firmware skeleton that:

- keeps the motor output in the OFF state on startup,
- uses the built-in LED as a simulated actuator during development,
- defines a configuration header for GPIO and safety values,
- provides a template for Wi-Fi credentials without committing secrets,
- documents the planned architecture and phased implementation path.

## Development notes

- The ESP8266 must never drive a mains motor directly.
- The motor output is simulated with the onboard LED until final switching hardware is available.
- Firebase remains the persistent configuration source, while MQTT is used for command delivery and status updates.
- Scheduling and runtime timers must execute on the ESP8266 locally.
