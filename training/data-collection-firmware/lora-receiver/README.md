# Data Collection LoRa Receiver

LoRa receiver (ESP32-WROOM-32 + RA-02/SX1276) that captures JSON payloads and prints one clean line per packet over Serial at 115200 baud. Use it with the `../../tools/serial_to_csv_ei.py` script to generate Edge Impulse–compatible CSV files.

Note: Lines starting with `#` are diagnostics and are ignored by the script.

## Quick start
- Wire the RA-02 using the pin mapping defined in the sketch.
- Build and flash to your ESP32-WROOM-32.
- Open the Serial Monitor at 115200 and verify JSON lines.
- Save to CSV:
  - Ensure the Serial Monitor/IDE is closed so the port is free.
  - See `../../tools/README.md` for how to run `serial_to_csv_ei.py`.

Match frequency/BW/SF/CR to the transmitter settings.
