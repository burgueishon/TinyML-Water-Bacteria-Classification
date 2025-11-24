// Data Collection LoRa Sender (ESP32-S3 + RA-02/SX1276)
// Sends real sensor readings as one JSON line per second over 433 MHz LoRa.
// Prints short diagnostics prefixed with '#'.
//
// Sensors included:
//  - DS18B20 (GPIO7) → temp_c (°C), non‑blocking conversion
//  - SHT41 (I²C: SDA=GPIO6, SCL=GPIO15) → amb_temp_c (°C)
//  - Turbidity SEN0189 (GPIO4, analog via 10k/10k divider) → turb_v (V, reconstructed)
//  - TDS SEN0244 (GPIO5, analog @3.3 V) → tds_v (V)
//  - pH SEN0161 (GPIO2, analog @5 V) → ph_v (V)
//
// Output JSON example (1 line/sec):
//   {"ts":1234,"temp_c":24.80,"amb_temp_c":25.10,"turb_v":3.876,"tds_v":0.198,"ph_v":1.965}
//   - ts: milliseconds since boot; temp_c uses 2 decimals; voltages use 3.
//
// LoRa pins (ESP32‑S3): SCK=41, MISO=39, MOSI=40, CS=10, RST=9, DIO0=8
// Libraries: Sandeep Mistry LoRa, OneWire, DallasTemperature, Adafruit SHT4x
// Notes:
//  - Analog channels use a 30‑sample median (sampled every 40 ms) for stable readings.
//  - Ensure pH module output stays within ESP32 ADC range; add a divider if needed.

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <Adafruit_SHT4x.h>

// ===== Pinout (ESP32‑S3) =====
// LoRa RA‑02
#define LORA_SCK   41
#define LORA_MISO  39
#define LORA_MOSI  40
#define LORA_SS    10
#define LORA_RST    9
#define LORA_DIO0   8

// Sensors
#define PIN_TURB    4   // ADC1_CH3 (through divider)
#define PIN_TDS     5   // ADC1_CH4
#define PIN_PH      2   // ADC1_CH1
#define PIN_DS18B20 7   // OneWire DATA (3.3V + 4.7k pull‑up)

// I2C for SHT41 (ambient temperature)
#define I2C_SDA_PIN 6
#define I2C_SCL_PIN 15
#define I2C_FREQ_HZ 400000

// ===== LoRa radio params (match these with the receiver) =====
static const long RADIO_FREQ      = 433E6;   // 433 MHz
static const long RADIO_BW        = 250E3;   // 250 kHz
static const int  RADIO_SF        = 7;       // SF7
static const int  RADIO_CR        = 5;       // 4/5
static const byte RADIO_SYNC_WORD = 0x12;

// ===== Sampling / filtering =====
static const uint32_t SAMPLE_INTERVAL_MS = 40;   // analog sampling cadence
static const uint32_t SEND_INTERVAL_MS   = 1000; // payload cadence
static const int      SCOUNT             = 30;   // samples per median window

// ===== DS18B20 setup =====
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18(&oneWire);
DeviceAddress dsAddr{};
bool dsPresent = false;
unsigned long dsConvStart = 0;
unsigned long dsConvWaitMs = 750; // updated from resolution
static const uint8_t DS_RES_BITS = 12;
bool dsBusy = false;
float lastTempC = NAN;

// ===== SHT41 ambient temperature =====
Adafruit_SHT4x sht4;
bool sht4Present = false;
float lastAmbTempC = NAN;

// ===== Analog ring buffers (store mV) =====
struct Ring {
  int buf[SCOUNT];
  int idx = 0;
  int filled = 0;
};
Ring rbTurb, rbTds, rbPh;

static int medianInt(const int *arr, int n) {
  int tmp[SCOUNT];
  for (int i = 0; i < n; i++) tmp[i] = arr[i];
  for (int j = 0; j < n - 1; j++)
    for (int i = 0; i < n - j - 1; i++)
      if (tmp[i] > tmp[i + 1]) { int t = tmp[i]; tmp[i] = tmp[i + 1]; tmp[i + 1] = t; }
  if (n & 1) return tmp[(n - 1) / 2];
  return (tmp[n / 2] + tmp[n / 2 - 1]) / 2;
}

static inline void rbPush(Ring &r, int mv) {
  r.buf[r.idx] = mv;
  r.idx = (r.idx + 1) % SCOUNT;
  if (r.filled < SCOUNT) r.filled++;
}

static bool loraReady = false;
static char loraPayload[120];

static bool initLoRa() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  LoRa.setSPIFrequency(8E6);
  bool ok = false;
  for (int attempts = 1; attempts <= 5; ++attempts) {
    if (LoRa.begin(RADIO_FREQ)) { ok = true; break; }
    Serial.print("# LoRa begin failed (attempt "); Serial.print(attempts); Serial.println(")");
    delay(300);
  }
  if (!ok) {
    Serial.println("# LoRa not ready; continuing without radio");
    loraReady = false;
    return false;
  }
  LoRa.setSignalBandwidth(RADIO_BW);
  LoRa.setSpreadingFactor(RADIO_SF);
  LoRa.setCodingRate4(RADIO_CR);
  LoRa.setSyncWord(RADIO_SYNC_WORD);
  LoRa.enableCrc();
  loraReady = true;
  Serial.println("# LoRa init OK");
  return true;
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && (millis() - t0) < 1500) { ; }

  Serial.println("# Data Collection LoRa Sender");
  Serial.println("# Sensors: DS18B20, SHT41(ambient), Turbidity(GPIO4), TDS(GPIO5), pH(GPIO2)");

#if defined(ARDUINO_ARCH_ESP32)
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_TURB, ADC_11db);
  analogSetPinAttenuation(PIN_TDS,  ADC_11db);
  analogSetPinAttenuation(PIN_PH,   ADC_11db);
#endif

  // I2C (SHT41)
#if defined(ARDUINO_ARCH_ESP32)
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_FREQ_HZ);
#else
  Wire.begin();
#endif
  if (sht4.begin(&Wire)) {
    sht4.setPrecision(SHT4X_HIGH_PRECISION);
    sht4.setHeater(SHT4X_NO_HEATER);
    sht4Present = true;
    Serial.println("# SHT4x OK (ambient temp)");
  } else {
    Serial.println("# SHT4x not detected – amb_temp_c will be NAN until present");
  }

  // DS18B20
  ds18.begin();
  ds18.setResolution(DS_RES_BITS);
  ds18.setWaitForConversion(false);
  dsConvWaitMs = DallasTemperature::millisToWaitForConversion(DS_RES_BITS);
  if (ds18.getAddress(dsAddr, 0)) {
    dsPresent = true;
    Serial.print("# DS18B20 OK | convWaitMs="); Serial.println(dsConvWaitMs);
  } else {
    Serial.println("# DS18B20 not detected – temp_c will be NAN until present");
  }

  initLoRa();
}

static void scheduleOrPollDs18() {
  unsigned long now = millis();
  if (!dsPresent) return;
  if (!dsBusy) {
    // schedule a new conversion roughly every SEND_INTERVAL_MS
    ds18.requestTemperatures();
    dsConvStart = now;
    dsBusy = true;
  } else if ((now - dsConvStart) >= dsConvWaitMs) {
    float c = ds18.getTempC(dsAddr);
    if (c != DEVICE_DISCONNECTED_C) lastTempC = c;
    dsBusy = false; // will schedule a new one in next call
  }
}

static void sampleAnalogs() {
#if defined(ARDUINO_ARCH_ESP32)
  rbPush(rbTurb, analogReadMilliVolts(PIN_TURB));
  rbPush(rbTds,  analogReadMilliVolts(PIN_TDS));
  rbPush(rbPh,   analogReadMilliVolts(PIN_PH));
#else
  int raw;
  raw = analogRead(PIN_TURB); rbPush(rbTurb, (int)((raw / 4095.0f) * 3300.0f));
  raw = analogRead(PIN_TDS);  rbPush(rbTds,  (int)((raw / 4095.0f) * 3300.0f));
  raw = analogRead(PIN_PH);   rbPush(rbPh,   (int)((raw / 4095.0f) * 3300.0f));
#endif
}

void loop() {
  static unsigned long lastSample = 0;
  static unsigned long lastSend = 0;

  unsigned long now = millis();

  // periodic analog sampling
  if ((now - lastSample) >= SAMPLE_INTERVAL_MS) {
    lastSample = now;
    sampleAnalogs();
    scheduleOrPollDs18();
  }

  // send every second once buffers are primed
  if ((now - lastSend) >= SEND_INTERVAL_MS) {
    lastSend = now;
    if (rbTurb.filled < SCOUNT || rbTds.filled < SCOUNT || rbPh.filled < SCOUNT) return;

    int mvTurb = medianInt(rbTurb.buf, SCOUNT);
    int mvTds  = medianInt(rbTds.buf,  SCOUNT);
    int mvPh   = medianInt(rbPh.buf,   SCOUNT);

    // Reconstruct sensor voltages in V
    float turb_v = (mvTurb / 1000.0f) * 2.0f; // divider 10k/10k → ×2
    float tds_v  = (mvTds  / 1000.0f);
    float ph_v   = (mvPh   / 1000.0f);
    float temp_c = lastTempC; // may be NAN until first DS read completes
    if (isnan(temp_c)) temp_c = 0.0f; // keep JSON numeric and parser-friendly

    // Read ambient temperature from SHT41 (blocking ~tens of ms, once per second)
    float amb_temp_c = NAN;
    if (sht4Present) {
      sensors_event_t h, t;
      if (sht4.getEvent(&h, &t)) {
        amb_temp_c = t.temperature;
        lastAmbTempC = amb_temp_c;
      }
    }
    if (isnan(amb_temp_c)) {
      // keep JSON numeric and stable even if not available yet
      amb_temp_c = 0.0f;
    }

    // Build compact JSON
    int n = snprintf(loraPayload, sizeof(loraPayload),
                     "{\"ts\":%lu,\"temp_c\":%.2f,\"amb_temp_c\":%.2f,\"turb_v\":%.3f,\"tds_v\":%.3f,\"ph_v\":%.3f}",
                     now, temp_c, amb_temp_c, turb_v, tds_v, ph_v);
    if (n <= 0 || n >= (int)sizeof(loraPayload)) {
      Serial.println("# WARN: payload truncated/format error");
      return;
    }

    // Print locally for debug
    Serial.println(loraPayload);

    // Send over LoRa
    if (loraReady) {
      if (LoRa.beginPacket() == 1) {
        LoRa.write((const uint8_t*)loraPayload, n);
        int ok = LoRa.endPacket(true);
        if (ok == 1) {
          Serial.print("# LoRa TX OK | bytes="); Serial.println(n);
        } else {
          Serial.println("# LoRa TX failed");
        }
      }
    }
  }
}
