# MQTT Gateway

LoRa → MQTT gateway for streaming water sensor JSON into Home Assistant.
Receives LoRa packets from the sensor node and publishes the JSON payload to an MQTT topic.

## Features
- Receives LoRa JSON at 433 MHz and forwards over MQTT.
- Publishes raw JSON payload to a configurable topic (configured in `secrets.h`).
- Non-blocking WiFi/MQTT reconnect logic with availability (LWT) topic.
- Same radio params and pin mapping as the training receiver.

## Hardware (ESP32-WROOM-32 + RA-02/SX1276)
- LoRa pins: `SCK=5, MISO=19, MOSI=27, NSS=18, RST=14, DIO0=26`.
- Serial: 115200 baud for diagnostics.

## Credentials via `secrets.h`
`secrets.h` contains placeholder values that must be replaced with your actual credentials before building.
- Edit `secrets.h` with your WiFi/MQTT settings before building.

## Dependencies (Arduino IDE/CLI)
- ESP32 core
- LoRa by Sandeep Mistry
- PubSubClient by Nick O'Leary

## MQTT Topics
- Raw JSON publish: `MQTT_TOPIC_RAW` (from `secrets.h`).
- Availability: `MQTT_TOPIC_AVAIL` publishes `online` / `offline` (LWT retained).

## Build & Flash
1) Install required libraries.
2) Edit `secrets.h` with your WiFi/MQTT credentials.
3) Select an ESP32-WROOM-32 board and correct port.
4) Compile and upload `mqtt_gateway.ino`.

## Notes
- The payload published is exactly the JSON received over LoRa (e.g. `{\"ts\":...,\"temp_c\":..., ...}`).
- You can add Home Assistant MQTT discovery later, or extend to publish split metrics per topic.
