# Enterococci Sensor Node

**Edge Impulse inference + Rolling Majority Voting + LoRa transmission**

Firmware that reads sensors, runs Edge Impulse inference with majority voting stabilization, and transmits results via 433 MHz LoRa to an MQTT gateway for Home Assistant integration.

## Purpose

- Real-time water quality monitoring with enterococci classification
- Stable inference through rolling majority voting (5-sample window)
- LoRa wireless transmission at 1Hz
- MQTT integration via gateway for Home Assistant dashboards
- Production-ready deployment

## Key Features

### Rolling Majority Voting
- **Window size:** 5 inferences
- **Update rate:** Every 1 second (new inference added)
- **Convergence:** Gradual stabilization over 4 seconds
- **Cold start:** Transmits from t=0 with partial voting (1/5, 2/5, ... 5/5)
- **Steady state:** Rolling window always at 5/5 after 4 seconds

### Benefits
- Eliminates single-inference noise
- Smooth transitions between safe/unsafe
- Immediate data availability (no 4-second delay)
- Confidence scores averaged across votes
- More reliable classification

## Hardware Requirements

### MCU
- ESP32-S3

### LoRa Module
- RA-02 (SX1276) on 433 MHz
- Pins: SCK=41, MISO=39, MOSI=40, CS=10, RST=9, DIO0=8

### Sensors
- **DS18B20** (GPIO7) - Water temperature sensor (OneWire)
- **SHT41** (I2C: SDA=GPIO6, SCL=GPIO15) - Ambient temperature & humidity
- **Turbidity SEN0189** (GPIO4, ADC1_CH3) - Turbidity sensor (through 10k/10k divider)
- **TDS SEN0244** (GPIO5, ADC1_CH4) - Total Dissolved Solids sensor
- **pH SEN0161** (GPIO2, ADC1_CH1) - pH sensor

### Important Notes
- Turbidity sensor uses a 10k/10k voltage divider (×2 correction in code)
- Ensure pH sensor output stays within ESP32 ADC range (0-3.3V)
- LoRa settings must match gateway: SF=7, BW=250kHz, CR=4/5, Sync=0x12

## Software Dependencies

### Arduino Libraries
1. **enterococci_inferencing** - Edge Impulse generated library (required)
2. **LoRa** - Sandeep Mistry LoRa library
3. **OneWire** - DS18B20 communication
4. **DallasTemperature** - DS18B20 driver
5. **Adafruit SHT4x** - SHT41 driver

### Installation

#### Edge Impulse Library
1. Open Arduino IDE
2. Sketch → Include Library → Add .ZIP Library
3. Navigate to: `../edge-impulse-library/ei-enterococci-arduino-1.0.4.zip`
4. Select the file and click "Open"
5. Restart Arduino IDE

#### Other Libraries (Arduino IDE)
```
Sketch → Manage Libraries → Search and install:
- LoRa by Sandeep Mistry
- OneWire by Paul Stoffregen
- DallasTemperature by Miles Burton
- Adafruit SHT4x Library
```

**Alternative (PlatformIO):**
```ini
[env:esp32-s3-devkitc-1]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
lib_deps =
    sandeep47/LoRa@^0.8.0
    milesburton/DallasTemperature@^3.11.0
    paulstoffregen/OneWire@^2.3.7
    adafruit/Adafruit SHT4x Library@^1.0.4
lib_extra_dirs = ../edge-impulse-library/
```

## Usage

### 1. Upload Firmware
```bash
# Arduino IDE
- Open sensor_node.ino
- Select board: ESP32S3 Dev Module
- Upload

```

### 2. Open Serial Monitor
- Baud rate: **115200**
- Monitor local output while LoRa transmits

### 3. Expected Output

**Startup:**
```
=== EI Enterococci – LoRa Sender ===
Model: enterococci classification (safe/unsafe)
Rolling majority voting: 5-inference window

SHT41 initialized (ambient temp/humidity)
DS18B20 initialized (water temp)
ADC initialized (turbidity, TDS, pH)
LoRa initialized (433MHz, SF7, BW=250kHz)

Ready! Starting inference + LoRa transmission loop...
```

**Cold Start (First 5 seconds - Progressive Voting):**
```
{"ts":1234,"temp_c":24.50,"amb_temp_c":25.10,"turb_v":3.200,"tds_v":0.198,"ph_v":1.965,"enterococcus_classification":"safe","classification_confidence":85.0}
# Voting: 1/5 samples | Current: safe(85.0%) | Voted: safe(85.0%)
# Timing: DSP=0ms, NN=4ms
# LoRa TX OK | bytes=152

{"ts":2234,"temp_c":24.52,"amb_temp_c":25.12,"turb_v":3.198,"tds_v":0.199,"ph_v":1.963,"enterococcus_classification":"safe","classification_confidence":83.5}
# Voting: 2/5 samples | Current: safe(82.0%) | Voted: safe(83.5%)
# Timing: DSP=0ms, NN=4ms
# LoRa TX OK | bytes=152

{"ts":3234,"temp_c":24.48,"amb_temp_c":25.08,"turb_v":3.202,"tds_v":0.197,"ph_v":1.967,"enterococcus_classification":"safe","classification_confidence":84.0}
# Voting: 3/5 samples | Current: safe(85.0%) | Voted: safe(84.0%)
# Timing: DSP=0ms, NN=4ms
# LoRa TX OK | bytes=152

{"ts":4234,"temp_c":24.51,"amb_temp_c":25.11,"turb_v":3.199,"tds_v":0.198,"ph_v":1.964,"enterococcus_classification":"safe","classification_confidence":83.8}
# Voting: 4/5 samples | Current: safe(83.0%) | Voted: safe(83.8%)
# Timing: DSP=0ms, NN=4ms
# LoRa TX OK | bytes=152

{"ts":5234,"temp_c":24.50,"amb_temp_c":25.10,"turb_v":3.200,"tds_v":0.198,"ph_v":1.965,"enterococcus_classification":"safe","classification_confidence":83.6}
# Voting: 5/5 samples | Current: safe(84.0%) | Voted: safe(83.6%)  ← STABLE
# Timing: DSP=0ms, NN=4ms
# LoRa TX OK | bytes=152
```

**Steady State (After 5 seconds - Rolling Window):**
```
{"ts":6234,"temp_c":24.49,"amb_temp_c":25.09,"turb_v":3.201,"tds_v":0.197,"ph_v":1.966,"enterococcus_classification":"safe","classification_confidence":83.8}
# Voting: 5/5 samples | Current: safe(84.0%) | Voted: safe(83.8%)
# Timing: DSP=0ms, NN=4ms
# LoRa TX OK | bytes=152
```

## Gateway Integration

### Compatible Gateway
- **Project:** `../mqtt-gateway/`
- **Function:** LoRa → MQTT transparent bridge
- **No modifications needed** - Gateway forwards JSON verbatim

### MQTT Topic
- Default: `sensors/water/raw`
- Configurable in gateway `secrets.h`

### Home Assistant Integration
JSON fields are automatically parsed by HA MQTT sensors:
- `ts` - Timestamp (milliseconds since boot)
- `temp_c` - Water temperature (°C)
- `amb_temp_c` - Ambient temperature (°C)
- `turb_v` - Turbidity voltage (V)
- `tds_v` - TDS voltage (V)
- `ph_v` - pH voltage (V)
- `enterococcus_classification` - Classification result ("safe" or "unsafe")
- `classification_confidence` - Confidence percentage (0-100%)

## Model Details

**Edge Impulse Project:** enterococci (ID: 829967)

**Model Type:** Binary Classification
- Class 0: "safe"
- Class 1: "unsafe"

**Input Features (5 sensors):**
1. `temp_c` - Water temperature (°C)
2. `amb_temp_c` - Ambient temperature (°C)
3. `turb_v` - Turbidity voltage (V)
4. `tds_v` - TDS voltage (V)
5. `ph_v` - pH voltage (V)

**Model Specifications:**
- Algorithm: Neural Network (quantized INT8)
- Compilation: EON Compiler (optimized)
- Input frame size: 5 features
- Window size: 1 sample (instant classification)
- Threshold: 0.6 (configurable)

**Memory Footprint:**
- Flash: ~27KB (compiled model)
- RAM: ~368 bytes (tensor arena) + ~100 bytes (voting buffers)
- Total: <30KB (well within ESP32-S3 limits)

**Performance:**
- DSP processing: <1ms (raw data passthrough)
- Neural network: <10ms (typical: 4-5ms)
- Total inference: <10ms per classification
- Voting overhead: <1ms

## Voting Algorithm Details

### Majority Vote Function
```cpp
MajorityResult majorityVote(InferenceResult* buffer, uint8_t valid_samples)
```

**Logic:**
1. Count votes for "safe" vs "unsafe"
2. Average confidence scores for each class
3. Winner = class with most votes
4. Confidence = average of winner's confidence scores
5. Tie = use most recent inference

**Example:**
```
Buffer: [safe(85%), unsafe(52%), safe(78%), safe(91%), safe(82%)]
        ↓
Votes: safe=4 votes, unsafe=1 vote
       safe_avg = (85+78+91+82)/4 = 84.0%
        ↓
Result: "safe" with 84.0% confidence
```

### Adaptive Window
- **t=0s:** 1/5 samples (100% weight on single inference)
- **t=1s:** 2/5 samples (50% each)
- **t=2s:** 3/5 samples (33% each)
- **t=3s:** 4/5 samples (25% each)
- **t=4s:** 5/5 samples (20% each) ← STABLE
- **t≥5s:** Rolling 5/5 (always 20% per inference)

## Troubleshooting

### Compilation Errors

**"LoRa.h: No such file"**
- Install LoRa library by Sandeep Mistry
- Library Manager → Search "LoRa" → Install

**"enterococci_inferencing.h: No such file"**
- Install Edge Impulse library (see Installation section)
- Restart Arduino IDE after installation

### Runtime Errors

**"LoRa not ready; continuing without radio"**
- Check LoRa module wiring (SCK, MISO, MOSI, CS, RST, DIO0)
- Verify RA-02 module power (3.3V)
- Check antenna connection

**"LoRa TX failed"**
- LoRa module may be busy
- Check power supply stability
- Verify frequency matches local regulations (433MHz)

**"DS18B20 not detected" / "SHT4x not detected"**
- Check sensor wiring and power
- Verify I2C connections (SDA=GPIO6, SCL=GPIO15) for SHT41
- Verify OneWire connection (GPIO7) for DS18B20

**Inference errors**
- Check available RAM
- Verify model library version

**No MQTT messages in Home Assistant**
- Verify LoRa gateway is running and connected
- Check LoRa settings match (SF, BW, CR, Sync Word)
- Verify MQTT broker connection on gateway
- Check MQTT topic configuration

## Files

```
sensor-node/
├── sensor_node.ino    # Main firmware
└── README.md          # This file
```

## License

MIT License - Part of the Enterococci Water Quality Monitoring project.
