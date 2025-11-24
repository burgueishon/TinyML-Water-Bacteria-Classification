// Enterococci Sensor Node
// ESP32-S3 + Sensors + Edge Impulse Inference + LoRa Transmission
// Firmware with rolling majority voting and 433 MHz LoRa transmission

/* Includes ---------------------------------------------------------------- */
#include <enterococci_inferencing.h>
#include <SPI.h>
#include <LoRa.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <Adafruit_SHT4x.h>

/* LoRa pins (ESP32-S3) ---------------------------------------------------- */
#define LORA_SCK   41
#define LORA_MISO  39
#define LORA_MOSI  40
#define LORA_SS    10
#define LORA_RST    9
#define LORA_DIO0   8

/* Sensor configuration ---------------------------------------------------- */
#define PIN_DS18B20  7    // OneWire DATA
#define PIN_TURB     4    // ADC1_CH3 (through divider)
#define PIN_TDS      5    // ADC1_CH4
#define PIN_PH       2    // ADC1_CH1
#define I2C_SDA_PIN  6
#define I2C_SCL_PIN  15

/* LoRa radio params (match with receiver) --------------------------------- */
#define RADIO_FREQ      433E6   // 433 MHz
#define RADIO_BW        250E3   // 250 kHz
#define RADIO_SF        7       // SF7
#define RADIO_CR        5       // 4/5
#define RADIO_SYNC_WORD 0x12

/* Constants --------------------------------------------------------------- */
#define TURB_DIVIDER_CORRECTION  2.0f  // 10k/10k divider
#define VOTE_WINDOW              5     // Number of inferences to vote on
#define INFERENCE_INTERVAL_MS    1000  // 1 second between inferences

/* Global variables -------------------------------------------------------- */
static const bool debug_nn = false;
static float sensor_values[EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME];
static char lora_payload[220];
static bool lora_ready = false;

// Sensor objects
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18(&oneWire);
Adafruit_SHT4x sht4;

// Sensor status
bool ds18_ready = false;
bool sht4_ready = false;

// Voting structures
struct InferenceResult {
    bool is_safe;
    float confidence;
};

InferenceResult vote_buffer[VOTE_WINDOW];
uint8_t vote_count = 0;   // How many valid samples (0-5)
uint8_t vote_index = 0;   // Circular buffer index (0-4)

/**
* @brief      Initialize LoRa module
*/
bool init_lora()
{
    SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
    LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
    LoRa.setSPIFrequency(8E6);

    bool ok = false;
    for (int attempts = 1; attempts <= 5; ++attempts) {
        if (LoRa.begin(RADIO_FREQ)) {
            ok = true;
            break;
        }
        Serial.print("LoRa init attempt ");
        Serial.print(attempts);
        Serial.println(" failed");
        delay(300);
    }

    if (!ok) {
        Serial.println("✗ LoRa init FAILED - will continue without radio");
        return false;
    }

    LoRa.setSignalBandwidth(RADIO_BW);
    LoRa.setSpreadingFactor(RADIO_SF);
    LoRa.setCodingRate4(RADIO_CR);
    LoRa.setSyncWord(RADIO_SYNC_WORD);
    LoRa.enableCrc();

    Serial.println("✓ LoRa initialized (433MHz, SF7, BW=250kHz)");
    return true;
}

/**
* @brief      Majority voting with adaptive window
*/
void majority_vote(const char** classification, float* confidence)
{
    if (vote_count == 0) {
        *classification = "unknown";
        *confidence = 0.0f;
        return;
    }

    int safe_votes = 0;
    int unsafe_votes = 0;
    float safe_conf_sum = 0.0f;
    float unsafe_conf_sum = 0.0f;

    for (int i = 0; i < vote_count; i++) {
        if (vote_buffer[i].is_safe) {
            safe_votes++;
            safe_conf_sum += vote_buffer[i].confidence;
        } else {
            unsafe_votes++;
            unsafe_conf_sum += vote_buffer[i].confidence;
        }
    }

    if (safe_votes > unsafe_votes) {
        *classification = "safe";
        *confidence = safe_conf_sum / safe_votes;
    } else if (unsafe_votes > safe_votes) {
        *classification = "unsafe";
        *confidence = unsafe_conf_sum / unsafe_votes;
    } else {
        // Tie: use most recent
        *classification = vote_buffer[vote_count - 1].is_safe ? "safe" : "unsafe";
        *confidence = vote_buffer[vote_count - 1].confidence;
    }
}

/**
* @brief      Arduino setup function
*/
void setup()
{
    Serial.begin(115200);
    while (!Serial && millis() < 2000);

    Serial.println("=== Enterococci Sensor Node ===");
    Serial.println("Model: enterococci classification (safe/unsafe)");
    Serial.println("Rolling majority voting: 5-inference window");
    Serial.println();

    // Init I2C
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    // Init SHT41
    if (sht4.begin(&Wire)) {
        sht4.setPrecision(SHT4X_HIGH_PRECISION);
        sht4.setHeater(SHT4X_NO_HEATER);
        sht4_ready = true;
        Serial.println("✓ SHT41 initialized (ambient temp/humidity)");
    } else {
        Serial.println("✗ SHT41 not found");
    }

    // Init DS18B20
    ds18.begin();
    ds18.setResolution(12);
    ds18.setWaitForConversion(false);
    if (ds18.getDeviceCount() > 0) {
        ds18_ready = true;
        Serial.println("✓ DS18B20 initialized (water temp)");
    } else {
        Serial.println("✗ DS18B20 not found");
    }

    // Init ADC
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_TURB, ADC_11db);
    analogSetPinAttenuation(PIN_TDS, ADC_11db);
    analogSetPinAttenuation(PIN_PH, ADC_11db);
    Serial.println("✓ ADC initialized (turbidity, TDS, pH)");

    // Init LoRa
    lora_ready = init_lora();

    Serial.println();
    Serial.println("Model expects:");
    Serial.println("  Inputs: " + String(EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME));
    Serial.println("  Axes: " + String(EI_CLASSIFIER_FUSION_AXES_STRING));
    Serial.println();
    Serial.println("Ready! Starting inference + LoRa transmission loop...");
    Serial.println("==========================================================");
    Serial.println();
}

/**
* @brief      Read all sensors
*/
void read_sensors()
{
    // Index 0: temp_c (Water temperature - DS18B20)
    if (ds18_ready) {
        ds18.requestTemperatures();
        delay(200);
        sensor_values[0] = ds18.getTempCByIndex(0);
        if (sensor_values[0] == DEVICE_DISCONNECTED_C) {
            sensor_values[0] = 0.0f;
        }
    } else {
        sensor_values[0] = 0.0f;
    }

    // Index 1: amb_temp_c (Ambient temperature - SHT41)
    if (sht4_ready) {
        sensors_event_t h, t;
        if (sht4.getEvent(&h, &t)) {
            sensor_values[1] = t.temperature;
        } else {
            sensor_values[1] = 0.0f;
        }
    } else {
        sensor_values[1] = 0.0f;
    }

    // Index 2: turb_v (Turbidity voltage)
    int mv_turb = analogReadMilliVolts(PIN_TURB);
    sensor_values[2] = (mv_turb / 1000.0f) * TURB_DIVIDER_CORRECTION;

    // Index 3: tds_v (TDS voltage)
    int mv_tds = analogReadMilliVolts(PIN_TDS);
    sensor_values[3] = mv_tds / 1000.0f;

    // Index 4: ph_v (pH voltage)
    int mv_ph = analogReadMilliVolts(PIN_PH);
    sensor_values[4] = mv_ph / 1000.0f;
}

/**
* @brief      Main loop - inference + voting + LoRa transmission
*/
void loop()
{
    unsigned long now = millis();

    // Read sensors
    read_sensors();

    // Run inference
    signal_t signal;
    int err = numpy::signal_from_buffer(sensor_values, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
    if (err != 0) {
        Serial.print("ERROR: signal_from_buffer failed (");
        Serial.print(err);
        Serial.println(")");
        delay(INFERENCE_INTERVAL_MS);
        return;
    }

    ei_impulse_result_t result = { 0 };
    err = run_classifier(&signal, &result, debug_nn);

    if (err != EI_IMPULSE_OK) {
        Serial.print("ERROR: run_classifier failed (");
        Serial.print(err);
        Serial.println(")");
        delay(INFERENCE_INTERVAL_MS);
        return;
    }

    // Store result in voting buffer
    InferenceResult current;
    if (result.classification[0].value > result.classification[1].value) {
        current.is_safe = true;
        current.confidence = result.classification[0].value * 100.0f;
    } else {
        current.is_safe = false;
        current.confidence = result.classification[1].value * 100.0f;
    }

    vote_buffer[vote_index] = current;
    vote_index = (vote_index + 1) % VOTE_WINDOW;
    if (vote_count < VOTE_WINDOW) {
        vote_count++;
    }

    // Perform majority vote
    const char* voted_class;
    float voted_conf;
    majority_vote(&voted_class, &voted_conf);

    // Build JSON payload
    int n = snprintf(lora_payload, sizeof(lora_payload),
                     "{\"ts\":%lu,\"temp_c\":%.2f,\"amb_temp_c\":%.2f,"
                     "\"turb_v\":%.3f,\"tds_v\":%.3f,\"ph_v\":%.3f,"
                     "\"enterococcus_classification\":\"%s\",\"classification_confidence\":%.1f}",
                     now, sensor_values[0], sensor_values[1], sensor_values[2],
                     sensor_values[3], sensor_values[4], voted_class, voted_conf);

    if (n <= 0 || n >= (int)sizeof(lora_payload)) {
        Serial.println("ERROR: JSON payload truncated");
        delay(INFERENCE_INTERVAL_MS);
        return;
    }

    // Print JSON
    Serial.println(lora_payload);

    // Print voting status
    Serial.print("# Voting: ");
    Serial.print(vote_count);
    Serial.print("/");
    Serial.print(VOTE_WINDOW);
    Serial.print(" samples | Current: ");
    Serial.print(current.is_safe ? "safe" : "unsafe");
    Serial.print("(");
    Serial.print(current.confidence, 1);
    Serial.print("%) | Voted: ");
    Serial.print(voted_class);
    Serial.print("(");
    Serial.print(voted_conf, 1);
    Serial.println("%)");

    Serial.print("# Timing: DSP=");
    Serial.print(result.timing.dsp);
    Serial.print("ms, NN=");
    Serial.print(result.timing.classification);
    Serial.println("ms");

    // Transmit via LoRa
    if (lora_ready) {
        if (LoRa.beginPacket() == 1) {
            LoRa.write((const uint8_t*)lora_payload, n);
            int ok = LoRa.endPacket(true);
            if (ok == 1) {
                Serial.print("# LoRa TX OK | bytes=");
                Serial.println(n);
            } else {
                Serial.println("# LoRa TX FAILED");
            }
        }
    } else {
        Serial.println("# LoRa not ready - skipping transmission");
    }

    Serial.println();
    delay(INFERENCE_INTERVAL_MS);
}
