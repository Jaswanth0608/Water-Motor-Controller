# Implementation plan

## Phase 1: firmware foundation and safe defaults
- Set up the PlatformIO project structure.
- Define the safe configuration values and GPIO placeholders.
- Keep the actuator OFF during startup.
- Add credential templates and documentation for secure secrets handling.

## Phase 2: Wi-Fi and MQTT connectivity
- Connect the ESP8266 to Wi-Fi.
- Create MQTT command and status topics.
- Implement reconnect and availability reporting.

## Phase 3: manual control and duration timers
- Validate incoming commands.
- Apply motor state changes.
- Support predefined and custom runtimes.
- Track remaining time with the monotonic `millis()` clock.

## Phase 4: schedule execution
- Receive schedules from Firebase or MQTT.
- Validate time windows and weekdays.
- Run scheduled ON/OFF events locally with time sync from NTP.
- Prevent duplicate executions of the same schedule event.

## Phase 5: mobile app integration
- Build the Flutter UI for manual control and schedule management.
- Integrate Firebase authentication and persistence.
- Display active timer and connection status.

## Phase 6: final hardware validation
- Replace the simulated output with a proper contactor/driver interface.
- Confirm voltage, current, and power requirements.
- Validate emergency shutoff and startup safety behavior.
