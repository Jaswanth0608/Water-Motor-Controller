# Hardware design notes

## Current development assumption

The final motor switching hardware has not yet been confirmed. Until the motor rating, phase configuration, and power specifications are known, the firmware uses a simulated actuator.

## Required final design

- ESP8266 NodeMCU with 3.3V GPIO logic only.
- Properly rated contactor or relay driver interface.
- Electrical isolation between the microcontroller and power circuit.
- Safety fuse and surge protection.
- Physical emergency OFF or manual cutout.
- Default OFF state on power-up and reset.

## Development placeholder

The onboard LED is used as a stand-in for the motor output to verify logic flow, state transitions, and safe startup behavior before final hardware is installed.

## Future considerations

- Ensure correct grounding and transient protection.
- Add fault detection or current feedback where required.
- Keep the design modular to support future multi-tank and multi-house expansions.
