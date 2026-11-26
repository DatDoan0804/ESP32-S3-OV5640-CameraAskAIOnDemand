#include "WiFiAuth.h"
#include <Preferences.h>
#include <WiFi.h>

static Preferences prefs;
static const char *NVS_NAMESPACE = "wifi_creds";
static const unsigned long TIMEOUT_MS = 10000;

static bool attemptWiFiConnection(const String &ssid, const String &pass) {
  if (ssid.length() == 0)
    return false;

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  WiFi.setSleep(false);

  Serial.print("Connecting to ");
  Serial.print(ssid);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected. IP: ");
    Serial.println(WiFi.localIP());
    return true;
  }

  WiFi.disconnect(true);
  return false;
}

static String readSerialLine(const char *prompt) {
  // Flush any leftover newline characters in the buffer
  while (Serial.available()) {
    Serial.read();
  }

  Serial.print(prompt);
  while (!Serial.available()) {
    delay(10);
  }

  String input = Serial.readStringUntil('\n');
  input.trim(); // Strips trailing '\r' or spaces
  Serial.println();
  return input;
}

void connectWithSavedCredentials() {
  prefs.begin(NVS_NAMESPACE, false); // false = read/write mode

  String savedSsid = prefs.getString("ssid", "");
  String savedPass = prefs.getString("pass", "");

  // 1. Try saved credentials first
  if (attemptWiFiConnection(savedSsid, savedPass)) {
    prefs.end();
    return;
  }

  Serial.println("No valid saved credentials or connection failed.");

  // 2. Loop until valid credentials are entered and verified
  while (true) {
    String newSsid = readSerialLine("Enter SSID: ");
    String newPass = readSerialLine("Enter Password: ");

    if (attemptWiFiConnection(newSsid, newPass)) {
      // Overwrites existing keys; only one pair is ever stored
      prefs.putString("ssid", newSsid);
      prefs.putString("pass", newPass);
      Serial.println("Credentials saved to flash.");
      break;
    }
    Serial.println("Connection failed. Try again.");
  }

  prefs.end();
}
