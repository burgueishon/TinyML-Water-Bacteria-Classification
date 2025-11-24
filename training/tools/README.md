# Tools – Serial to CSV

PC-side utility for capturing and converting Serial logs into Edge Impulse–compatible CSV files.

## `serial_to_csv_ei.py`

Reads from a serial port and writes a CSV with a `timestamp` column (milliseconds since start) using Edge Impulse–friendly headers. Expects line‑delimited JSON from the LoRa receiver with the following keys: `{ts,temp_c,amb_temp_c,turb_v,tds_v,ph_v}`.

Requirements:
- Python 3.8+
- `pip install pyserial`
Notes:
- Default baud rate is `115200`. Change with `--baud` if needed (should match the LoRa receiver).

### Usage (LoRa receiver → EI CSV)

Example:
```
python3 serial_to_csv_ei.py --port <serial_port> --outfile water_sensors.csv
```

Useful options:
- `--flush-ms 300` discard data for N ms after opening the port.
- `--duration 120` stop after N seconds.

Output columns: `timestamp,temp_c,amb_temp_c,turb_v,tds_v,ph_v`

Edge Impulse import:
- Studio > Data acquisition > Upload data.

Help:
- Use `-h` or `--help` to list all available options.

Advanced: custom schema
- You can adapt the script to other applications by editing `REQUIRED_JSON_SCHEMA` inside `serial_to_csv_ei.py` to match your JSON keys.
- Keep a numeric `ts` field (milliseconds) so the script can normalize timestamps starting at 0 ms. The CSV header will be `timestamp` plus your fields in the order listed (excluding `ts`).
