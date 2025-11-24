# Data Collection LoRa Sender

Reads multiple sensors and transmits one compact JSON object per second over 433 MHz LoRa. Pair with the LoRa receiver and the `serial_to_csv_ei.py` Python script to generate Edge Impulse–ready CSV files.

Transmits real sensor readings over LoRa as JSON at ~1 Hz:
- `temp_c` (DS18B20 on GPIO7)
- `amb_temp_c` (SHT41 via I²C SDA=GPIO6, SCL=GPIO15)
- `turb_v` (SEN0189 on GPIO4; A0 through 10k/10k divider → reconstructed voltage)
- `tds_v` (SEN0244 on GPIO5; at 3.3 V)
- `ph_v` (SEN0161 on GPIO2; at 5 V)

## JSON schema
```
{"ts":1234,"temp_c":24.8,"amb_temp_c":25.1,"turb_v":3.876,"tds_v":0.198,"ph_v":1.965}
```
- `ts`: milliseconds since boot.
- Formatting: `temperature` (2 decimals), voltages (3 decimals).

## Pins (ESP32‑S3)
- LoRa RA‑02 (SX1276): `SCK=41, MISO=39, MOSI=40, CS=10, RST=9, DIO0=8`.
- DS18B20: `GPIO7` + 4.7 kΩ pull‑up to 3V3.
- I²C (SHT41): `SDA=GPIO6`, `SCL=GPIO15` at 400 kHz.
- Turbidity: `GPIO4` (ADC1_CH3) + 10k/10k divider (A0→ADC, ADC→GND).
- TDS: `GPIO5` (ADC1_CH4), 3.3 V supply.
- pH: `GPIO2` (ADC1_CH1), 5 V supply.

Radio settings: match the receiver (433 MHz, BW 250 kHz, SF7, CR 4/5, SyncWord 0x12, CRC on).

## Sampling / filtering
- Analog signals: sample every 40 ms, median filter with 30-sample window; warm‑up ≈ 1.2 s.
- DS18B20: non‑blocking conversion (12‑bit). Uses last valid value.
- SHT41 (ambient): read once per second in high‑precision mode; heater off.
- Send cadence: 1 Hz.

## Receiver and CSV capture
- See `../lora-receiver/README.md` for flashing and monitoring the receiver.
- See `../../tools/README.md` for running `serial_to_csv_ei.py` to create an Edge Impulse–friendly CSV.
The script expects this schema and produces `timestamp,temp_c,amb_temp_c,turb_v,tds_v,ph_v`.
