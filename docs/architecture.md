# Architecture overview

## System roles

### Flutter mobile application
- Handles authentication and user sessions.
- Sends manual on/off commands and runtime duration requests.
- Creates, edits, and deletes schedules.
- Displays motor state, connectivity, and active timer status.

### Firebase
- Stores user-related metadata and controller configuration.
- Persists schedule definitions and admin configuration.
- Provides the source-of-truth data for saved schedules.
- Does not directly execute motor operations.

### MQTT
- Delivers user commands and schedule updates to the device.
- Publishes status, availability, and acknowledgements.
- Uses TLS and device authentication through topic permissions.

### ESP8266 firmware
- Connects to Wi-Fi and maintains MQTT communication.
- Executes local duration timers and scheduling logic.
- Persists the last valid schedule configuration.
- Publishes state and acknowledges remote commands.

## Safety design

- Default state is OFF after boot and reset.
- A physical emergency OFF path remains required in the final hardware design.
- The output is represented by an LED during early development and testing.
- A maximum safe runtime limit prevents indefinite operation.

## Extensibility

The current architecture is intentionally designed to allow future expansion to multiple tanks and houses without changing the core control model.
