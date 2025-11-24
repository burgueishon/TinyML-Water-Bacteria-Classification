// EI MQTT Gateway – LoRa (RA-02/SX1276) → MQTT (ESP32)
// Receives JSON over LoRa and republishes the same JSON over MQTT for Home Assistant.
// Lines starting with '#' are diagnostics on Serial only.

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"  // Provide WiFi/MQTT credentials and topics

// ===== LoRa pin mapping for ESP32-WROOM-32(D) + RA-02 (SX1276) =====
#define LORA_SCK   5
#define LORA_MISO 19
#define LORA_MOSI 27
#define LORA_SS   18  // aka NSS
#define LORA_RST  14
#define LORA_DIO0 26

// ===== Radio parameters (match the LoRa sender) =====
static const long RADIO_FREQ      = 433E6;   // 433 MHz
static const long RADIO_BW        = 250E3;   // 250 kHz
static const int  RADIO_SF        = 7;       // Spreading Factor 7
static const int  RADIO_CR        = 5;       // Coding Rate 4/5
static const byte RADIO_SYNC_WORD = 0x12;    // Sync word

// ===== WiFi + MQTT =====
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

static String clientId;

static inline void rstrip_crlf(String &s) {
  while (s.length() && (s[s.length() - 1] == '\n' || s[s.length() - 1] == '\r')) {
    s.remove(s.length() - 1);
  }
}

static void wifiConnect() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.print("# WiFi: connecting to "); Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print('.');
    if ((millis() - t0) > 20000) {  // 20s attempt window
      Serial.println("\n# WiFi: retrying...");
      WiFi.disconnect();
      delay(WIFI_RETRY_DELAY_MS);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      t0 = millis();
    }
  }
  Serial.print("\n# WiFi: connected | IP="); Serial.println(WiFi.localIP());
}

static void mqttEnsureConnected() {
  if (mqtt.connected()) return;
  mqtt.setServer(MQTT_HOST, MQTT_PORT);

  // Build unique client ID from prefix + chip ID
  uint64_t chipId = ESP.getEfuseMac();
  clientId = String(MQTT_CLIENT_ID_PREFIX) + String((uint32_t)(chipId & 0xFFFFFFFF), HEX);

  Serial.print("# MQTT: connecting to "); Serial.print(MQTT_HOST); Serial.print(":"); Serial.println(MQTT_PORT);
  bool ok = false;
  // Use credentials only if provided (non-empty username)
  if (strlen(MQTT_USERNAME) > 0) {
    ok = mqtt.connect(clientId.c_str(), MQTT_USERNAME, MQTT_PASSWORD, MQTT_TOPIC_AVAIL, 0, true, "offline");
  } else {
    ok = mqtt.connect(clientId.c_str(), MQTT_TOPIC_AVAIL, 0, true, "offline");
  }
  if (ok) {
    Serial.println("# MQTT: connected");
    mqtt.publish(MQTT_TOPIC_AVAIL, "online", true);
  } else {
    Serial.print("# MQTT: connect failed, rc="); Serial.println(mqtt.state());
    delay(MQTT_RETRY_DELAY_MS);
  }
}

static void initLoRa() {
  // Initialize SPI with custom pins
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
  // Map LoRa pins
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  int attempts = 0;
  while (!LoRa.begin(RADIO_FREQ)) {
    attempts++;
    Serial.print("# LoRa init failed (attempt "); Serial.print(attempts); Serial.println(")");
    delay(1000);
  }

  // Configure radio to match transmitter
  LoRa.setSignalBandwidth(RADIO_BW);
  LoRa.setSpreadingFactor(RADIO_SF);
  LoRa.setCodingRate4(RADIO_CR);
  LoRa.setSyncWord(RADIO_SYNC_WORD);
  LoRa.enableCrc();

  Serial.println("# LoRa init OK");
  Serial.print("# Freq: "); Serial.print(RADIO_FREQ / 1e6); Serial.println(" MHz");
  Serial.print("# BW: "); Serial.print(RADIO_BW / 1e3); Serial.println(" kHz");
  Serial.print("# SF: "); Serial.println(RADIO_SF);
  Serial.print("# CR: 4/"); Serial.println(RADIO_CR);
  Serial.print("# SyncWord: 0x"); Serial.println(RADIO_SYNC_WORD, HEX);
  Serial.println("# CRC: enabled");
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && (millis() - t0) < 2000) { ; }

  Serial.println("# EI MQTT Gateway – LoRa → MQTT");

  initLoRa();
  wifiConnect();
  mqttEnsureConnected();
}

void loop() {
  // Keep WiFi/MQTT alive
  if (WiFi.status() != WL_CONNECTED) {
    wifiConnect();
  }
  if (!mqtt.connected()) {
    mqttEnsureConnected();
  }
  mqtt.loop();

  // Non-blocking check for incoming LoRa packet
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String payload;
    payload.reserve(packetSize + 4);
    while (LoRa.available()) {
      char c = (char)LoRa.read();
      payload += c;
    }

    rstrip_crlf(payload);

    if (payload.length() > 0) {
      // Print the raw JSON for local diagnostics
      Serial.println(payload);
      // Publish raw JSON to MQTT topic
      bool sent = mqtt.publish(MQTT_TOPIC_RAW, payload.c_str(), false);
      if (!sent) {
        Serial.println("# MQTT: publish failed");
      } else {
        Serial.print("# MQTT: published bytes="); Serial.println(payload.length());
      }
    } else {
      Serial.println("# Warning: received empty payload");
    }

    // Optional diagnostics
    Serial.print("# Packet received | RSSI: ");
    Serial.print(LoRa.packetRssi());
    Serial.print(" dBm | SNR: ");
    Serial.print(LoRa.packetSnr(), 1);
    Serial.println(" dB");
  }

  delay(2);
}

