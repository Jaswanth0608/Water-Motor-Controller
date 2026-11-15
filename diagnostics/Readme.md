# ESP8266 Diagnostics

This utility helps verify that your ESP8266 NodeMCU board is working correctly before setting up the Smart Water Controller.

It checks basic hardware information, memory, Wi-Fi connectivity, and internet access.

## 1. Hardware Requirements

- ESP8266 NodeMCU development board
- USB data cable
- Computer with Visual Studio Code
- Wi-Fi connection (for network tests)

## 2. Development Setup

This utility uses:

- Visual Studio Code
- PlatformIO IDE extension
- Arduino framework
- C++

The PlatformIO configuration is already provided in `platformio.ini`.

## 3. Configure Wi-Fi Credentials

Wi-Fi credentials are stored separately so they are not exposed in the GitHub repository.

1. Navigate to the `include/` directory.
2. Copy `secrets.example.h`.
3. Rename the copied file to `secrets.h`.
4. Add your Wi-Fi name and password.

Example:

```cpp
#pragma once

#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
```

The diagnostic code uses these credentials to connect to your Wi-Fi network.

**Important:** Never commit `secrets.h` to GitHub. It is already excluded through `.gitignore`. Only `secrets.example.h` should be committed.

## 4. Run Diagnostics

### Step 1: Open the Project

Open the `diagnostics` folder in Visual Studio Code.

### Step 2: Connect the ESP8266

Connect your NodeMCU using a USB data cable.

On Windows, open Device Manager → Ports (COM & LPT) and identify the board's COM port.

### Step 3: Build

Click the PlatformIO **Build (✓)** button in the VS Code status bar.

This compiles the diagnostic code and checks for errors.

### Step 4: Upload

Click the PlatformIO **Upload (→)** button.

This uploads the compiled firmware to your ESP8266 board.

### Step 5: Open Serial Monitor

Open the PlatformIO Serial Monitor.

The baud rate is configured to **115200**.

You should now see the diagnostic results.

## 5. Tests Performed

The diagnostic utility performs the following checks:

| Test | Purpose |
|---|---|
| Chip Information | Identifies the ESP8266 and retrieves processor information. |
| Flash Information | Checks available flash memory. |
| Memory Information | Checks available heap memory. |
| LED Test | Verifies the onboard LED. |
| Wi-Fi Scan | Lists nearby Wi-Fi networks and signal strengths. |
| Wi-Fi Connection | Connects to your configured Wi-Fi network. |
| DNS Test | Checks hostname resolution. |
| Internet Test | Checks basic internet connectivity using HTTP. |
| NTP Test | Checks time synchronization using an NTP server. |

A final summary displays the number of passed, failed, and skipped tests.

## 6. Troubleshooting

**Board not detected**
- Try another USB data cable.
- Check the COM port in Device Manager.
- Install the CP210x USB-to-UART driver if required.

**Build command not found**
- Verify that the PlatformIO IDE extension is installed and enabled.
- Restart VS Code.
- Open PlatformIO Home using `Ctrl + Shift + P` → `PlatformIO: Home`.

**Upload failed**
- Verify the selected COM port.
- Close Serial Monitor before uploading.
- Check the USB connection.

**Wi-Fi connection failed**
- Verify the SSID and password in `secrets.h`.
- Ensure the Wi-Fi network is available and supports 2.4 GHz connections.

## 7. Next Step

Once the diagnostic tests pass, proceed to the Smart Water Controller setup and firmware configuration.

This diagnostic utility only verifies the ESP8266 board and its basic connectivity. It does not control the motor or monitor water levels.