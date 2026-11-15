
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <time.h>
#include "secrets.h"

// ==========================================
// TEST CONFIGURATION
// ==========================================

#define LED_PIN LED_BUILTIN

int passed = 0;
int failed = 0;
int skipped = 0;

// ==========================================
// TEST RESULT HELPER
// ==========================================

void printResult(String testName, bool success) {
  Serial.print("[");
  Serial.print(success ? "PASS" : "FAIL");
  Serial.print("] ");
  Serial.println(testName);

  if (success) {
    passed++;
  } else {
    failed++;
  }
}

void printSkipped(String testName) {
  Serial.print("[SKIP] ");
  Serial.println(testName);
  skipped++;
}

// ==========================================
// TEST 1: CHIP INFORMATION
// ==========================================

void testChipInformation() {

  Serial.println("\n========== CHIP INFORMATION ==========");

  Serial.print("Chip Model: ");
  Serial.println("ESP8266");

  Serial.print("Chip ID: ");
  Serial.println(ESP.getChipId(), HEX);

  Serial.print("CPU Frequency: ");
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(" MHz");

  Serial.print("SDK Version: ");
  Serial.println(ESP.getSdkVersion());

  Serial.print("Core Version: ");
  Serial.println(ESP.getCoreVersion());

  Serial.print("Reset Reason: ");
  Serial.println(ESP.getResetReason());

  printResult("ESP8266 chip identification",
              ESP.getChipId() != 0);
}

// ==========================================
// TEST 2: FLASH MEMORY
// ==========================================

void testFlashMemory() {

  Serial.println("\n========== FLASH MEMORY ==========");

  uint32_t flashSize = ESP.getFlashChipRealSize();
  uint32_t flashConfigured = ESP.getFlashChipSize();

  Serial.print("Physical Flash: ");
  Serial.print(flashSize / 1024);
  Serial.println(" KB");

  Serial.print("Configured Flash: ");
  Serial.print(flashConfigured / 1024);
  Serial.println(" KB");

  Serial.print("Flash Speed: ");
  Serial.print(ESP.getFlashChipSpeed() / 1000000);
  Serial.println(" MHz");

  printResult("Flash memory configuration",
              flashSize > 0 &&
              flashConfigured > 0 &&
              flashConfigured <= flashSize);
}

// ==========================================
// TEST 3: RAM MEMORY
// ==========================================

void testMemory() {

  Serial.println("\n========== MEMORY TEST ==========");

  uint32_t freeHeap = ESP.getFreeHeap();

  Serial.print("Free Heap: ");
  Serial.print(freeHeap);
  Serial.println(" bytes");

  Serial.print("Heap Fragmentation: ");
  Serial.print(ESP.getHeapFragmentation());
  Serial.println("%");

  printResult("RAM availability", freeHeap > 10000);
}

// ==========================================
// TEST 4: ONBOARD LED
// ==========================================

void testLED() {

  Serial.println("\n========== LED TEST ==========");

  Serial.println("Blinking onboard LED 5 times...");

  pinMode(LED_PIN, OUTPUT);

  for (int i = 0; i < 5; i++) {

    digitalWrite(LED_PIN, LOW);
    delay(300);

    digitalWrite(LED_PIN, HIGH);
    delay(300);
  }

  printResult("LED test command executed", true);

  Serial.println("Check whether the onboard LED blinked.");
}

// ==========================================
// TEST 5: WIFI SCAN
// ==========================================

void testWiFiScan() {

  Serial.println("\n========== WIFI SCAN ==========");

  WiFi.mode(WIFI_STA);

  Serial.println("Scanning nearby Wi-Fi networks...");

  int networks = WiFi.scanNetworks();

  if (networks < 0) {
    printResult("Wi-Fi scanning", false);
    return;
  }

  Serial.print("Networks found: ");
  Serial.println(networks);

  for (int i = 0; i < networks; i++) {

    Serial.print(i + 1);
    Serial.print(". ");

    Serial.print(WiFi.SSID(i));

    Serial.print(" | Signal: ");

    Serial.print(WiFi.RSSI(i));

    Serial.println(" dBm");
  }

  printResult("Wi-Fi scanning", true);

  WiFi.scanDelete();
}

// ==========================================
// TEST 6: WIFI CONNECTION
// ==========================================

bool testWiFiConnection() {

  Serial.println("\n========== WIFI CONNECTION ==========");

  if (strlen(WIFI_SSID) == 0 ||
      strcmp(WIFI_SSID, "YOUR_WIFI_NAME") == 0) {

    printSkipped("Wi-Fi connection - credentials not configured");
    return false;
  }

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {

    printResult("Wi-Fi connection", false);
    return false;
  }

  Serial.println("Connected successfully!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());

  Serial.print("Signal Strength: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  printResult("Wi-Fi connection", true);

  return true;
}

// ==========================================
// TEST 7: DNS RESOLUTION
// ==========================================

void testDNS() {

  Serial.println("\n========== DNS TEST ==========");

  if (WiFi.status() != WL_CONNECTED) {
    printSkipped("DNS resolution - Wi-Fi unavailable");
    return;
  }

  IPAddress ip;

  bool success = WiFi.hostByName("example.com", ip) == 1;

  if (success) {

    Serial.print("example.com IP: ");
    Serial.println(ip);
  }

  printResult("DNS resolution", success);
}

// ==========================================
// TEST 8: INTERNET CONNECTION
// ==========================================

void testInternet() {

  Serial.println("\n========== INTERNET TEST ==========");

  if (WiFi.status() != WL_CONNECTED) {
    printSkipped("Internet connectivity - Wi-Fi unavailable");
    return;
  }

  WiFiClient client;

  Serial.println("Connecting to example.com:80");

  bool connected = client.connect("example.com", 80);

  if (connected) {

    client.print(
      "GET / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Connection: close\r\n\r\n"
    );

    unsigned long start = millis();

    while (!client.available() &&
           millis() - start < 5000) {
      delay(50);
    }

    if (client.available()) {

      String response = client.readStringUntil('\n');

      Serial.print("HTTP Response: ");
      Serial.println(response);

      printResult("Internet HTTP request", true);

    } else {

      printResult("Internet HTTP request", false);
    }

    client.stop();

  } else {

    printResult("Internet HTTP connection", false);
  }
}

// ==========================================
// TEST 9: NTP TIME SYNCHRONIZATION
// ==========================================

void testNTP() {

  Serial.println("\n========== NTP TIME TEST ==========");

  if (WiFi.status() != WL_CONNECTED) {
    printSkipped("NTP synchronization - Wi-Fi unavailable");
    return;
  }

  configTime(0, 0, "pool.ntp.org");

  Serial.println("Synchronizing time...");

  time_t now = 0;

  unsigned long start = millis();

  while (now < 100000 &&
         millis() - start < 15000) {

    delay(500);
    time(&now);
  }

  if (now >= 100000) {

    Serial.print("UTC Time: ");
    Serial.println(ctime(&now));

    printResult("NTP time synchronization", true);

  } else {

    printResult("NTP time synchronization", false);
  }
}

// ==========================================
// MAIN SETUP
// ==========================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println("\n\n");
  Serial.println("==================================");
  Serial.println("  ESP8266 HARDWARE DIAGNOSTICS");
  Serial.println("==================================");

  passed = 0;
  failed = 0;
  skipped = 0;

  testChipInformation();

  testFlashMemory();

  testMemory();

  testLED();

  testWiFiScan();

  bool wifiConnected = testWiFiConnection();

  if (wifiConnected) {

    testDNS();

    testInternet();

    testNTP();
  }

  // ========================================
  // FINAL SUMMARY
  // ========================================

  Serial.println("\n==================================");
  Serial.println("       DIAGNOSTIC SUMMARY");
  Serial.println("==================================");

  Serial.print("Passed: ");
  Serial.println(passed);

  Serial.print("Failed: ");
  Serial.println(failed);

  Serial.print("Skipped: ");
  Serial.println(skipped);

  Serial.println("----------------------------------");

  if (failed == 0) {
    Serial.println("ALL EXECUTED TESTS PASSED!");
  } else {
    Serial.println("SOME TESTS FAILED. CHECK ABOVE.");
  }

  Serial.println("==================================");
}

void loop() {

  // Diagnostic tests run once.
  // No repeated operations required.

}
