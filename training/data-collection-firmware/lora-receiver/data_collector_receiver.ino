// LoRa Receiver for ESP32-WROOM-32(D) + RA-02 (SX1276)
// Library: Sandeep Mistry LoRa (https://github.com/sandeepmistry/arduino-LoRa)
// Purpose: Receive JSON payloads at 433 MHz and print them line-by-line over Serial.
// Hardware wiring (ESP32-WROOM-32(D) ↔ RA-02):
//   SCK  → GPIO 5
//   MISO → GPIO 19
//   MOSI → GPIO 27
//   NSS  → GPIO 18
//   RST  → GPIO 14
//   DIO0 → GPIO 26
//   VCC  → 3V3
//   GND  → GND

#include <SPI.h>
#include <LoRa.h>

// Pin mapping for RA-02 on ESP32-WROOM-32(D)
#define LORA_SCK   5
#define LORA_MISO 19
#define LORA_MOSI 27
#define LORA_SS   18  // aka NSS
#define LORA_RST  14
#define LORA_DIO0 26

// Radio parameters
static const long RADIO_FREQ      = 433E6;   // 433 MHz
static const long RADIO_BW        = 250E3;   // 250 kHz
static const int  RADIO_SF        = 7;       // Spreading Factor 7
static const int  RADIO_CR        = 5;       // Coding Rate 4/5
static const byte RADIO_SYNC_WORD = 0x12;    // Sync word

// Trim trailing CR/LF from a String (to ensure printing a single clean line)
static inline void rstrip_crlf(String &s) {
  while (s.length() && (s[s.length() - 1] == '\n' || s[s.length() - 1] == '\r')) {
    s.remove(s.length() - 1);
  }
}

void setup() {
  Serial.begin(115200);
  // Give USB serial a moment (useful when powering via USB)
  unsigned long start = millis();
  while (!Serial && (millis() - start) < 2000) {
    ;
  }

  Serial.println("# Booting LoRa receiver...");

  // Initialize SPI with custom pins
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
  // Map LoRa pins
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  // Retry LoRa begin until it succeeds (non-blocking-ish with small delay)
  int attempts = 0;
  while (!LoRa.begin(RADIO_FREQ)) {
    attempts++;
    Serial.print("# LoRa init failed (attempt ");
    Serial.print(attempts);
    Serial.println(")");
    delay(1000);
  }

  // Configure radio to match transmitter
  LoRa.setSignalBandwidth(RADIO_BW);
  LoRa.setSpreadingFactor(RADIO_SF);
  LoRa.setCodingRate4(RADIO_CR);
  LoRa.setSyncWord(RADIO_SYNC_WORD);
  LoRa.enableCrc();

  Serial.println("LoRa init OK");
  Serial.print("# Freq: "); Serial.print(RADIO_FREQ / 1e6); Serial.println(" MHz");
  Serial.print("# BW: "); Serial.print(RADIO_BW / 1e3); Serial.println(" kHz");
  Serial.print("# SF: "); Serial.println(RADIO_SF);
  Serial.print("# CR: 4/"); Serial.println(RADIO_CR);
  Serial.print("# SyncWord: 0x"); Serial.println(RADIO_SYNC_WORD, HEX);
  Serial.println("# CRC: enabled");
}

void loop() {
  // Non-blocking check for incoming packet
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    // Read full payload
    String payload;
    payload.reserve(packetSize + 4);
    while (LoRa.available()) {
      char c = (char)LoRa.read();
      // Keep content as-is; we'll trim trailing CR/LF after reading
      payload += c;
    }

    // Normalize line ending: strip trailing CR/LF so we print exactly one line
    rstrip_crlf(payload);

    // Print the payload as a single line (for Python line-by-line parsing)
    // Example: {"ts":10234,"ax":0.123,"ay":...}
    if (payload.length() > 0) {
      Serial.println(payload);
    } else {
      // In case of empty payload, still show a diagnostic line
      Serial.println("# Warning: received empty payload");
    }

    // Optional diagnostics (prefix with '#' so they’re easy to ignore in parsers)
    Serial.print("# Packet received | RSSI: ");
    Serial.print(LoRa.packetRssi());
    Serial.print(" dBm | SNR: ");
    Serial.print(LoRa.packetSnr(), 1);
    Serial.println(" dB");
  }

  // Short yield to keep loop responsive without blocking
  delay(2);
}

