# Smart Water Controller

ESP8266 NodeMCU v2 firmware for MQTT pump control, a local toggle switch, and
release-based OTA updates. The relay is forced OFF at startup and after the
20-minute maximum run time.

## Initial USB setup

1. Install [VS Code](https://code.visualstudio.com/) and the PlatformIO IDE
   extension, then open this `firmware` folder as a PlatformIO project.
2. Copy `src/secrets.example.h` to `src/secrets.h` and fill in the Wi-Fi and
   MQTT broker values. Leave `MQTT_USER` and `MQTT_PASS` empty for a broker
   configured without authentication.
3. Connect the NodeMCU by USB, select the `nodemcuv2` environment, and run
   **PlatformIO: Upload**. Open the serial monitor at 115200 baud to check
   connection messages.

The firmware uses MQTT topic prefix `swc/controller-001`:

| Purpose | Topic | Payload |
| --- | --- | --- |
| Command | `swc/controller-001/pump/control` | `ON` or `OFF` |
| Retained state | `swc/controller-001/pump/status` | `ON` or `OFF` |
| OTA request | `swc/controller-001/pump/ota` | Release version, e.g. `1.0.1` |

### Free phone dashboard example

Install the free **IoT MQTT Panel** app, create a broker connection using the
same host and credentials as the firmware, and use TLS/port `8883` for HiveMQ
Cloud. Add two publish buttons on the control topic with exact payloads `ON`
and `OFF`, then add a text or indicator panel subscribed to the status topic.
The app must be able to reach the broker from the phone's network.

Other MQTT phone dashboard apps can be configured the same way. TLS is enabled
on port 8883, but this simple first iteration does not validate the broker's
TLS certificate; do not rely on it to protect against a hostile network or
broker impersonation.

The GitHub OTA download also uses HTTPS without certificate validation. Only
use the OTA path with a trusted network; certificate validation should be
added before deploying where an attacker could intercept device traffic.

## GitHub OTA workflow

Add these repository Actions secrets: `WIFI_SSID`, `WIFI_PASSWORD`,
`MQTT_BROKER`, `MQTT_PORT`, `MQTT_USER`, and `MQTT_PASS`. Push to `main` to
build the firmware, upload `firmware.bin` and `version.txt` to the `latest`
GitHub Release, then publish the version to the OTA topic. For no-auth MQTT
testing, set `MQTT_USER` and `MQTT_PASS` to empty strings.

Update both `version.txt` and `CURRENT_VERSION` in `src/main.cpp` for each
firmware release. OTA downloads the public release asset from this repository
and reboots only after a successful flash. The relay is turned OFF before the
download begins.

## Wiring and electrical safety

- Relay input: NodeMCU `D1` (GPIO5). The firmware defaults to an active-LOW
  relay (`RELAY_ON = LOW`); adjust `RELAY_ON`/`RELAY_OFF` for your module.
- Wall switch: a low-voltage, isolated dry-contact toggle switch between
  `D5` (GPIO14) and `GND`. The input uses `INPUT_PULLUP`; either debounced
  switch transition toggles the pump state.
- Relay power terminals: connect the supply to `AC IN` and the motor to
  `MOTOR COM` and `MOTOR NO` according to the relay module's markings and
  rated wiring diagram.
- Keep the `SWITCH` circuit electrically isolated from all mains terminals.
  Never connect mains voltage to the NodeMCU or GPIO pins. Mains wiring and
  enclosure installation must be performed by a qualified electrician using
  appropriately rated, isolated equipment.

For bench testing without a relay, change `RELAY_PIN` to `LED_BUILTIN` and
choose output levels matching the board's active-low LED.
