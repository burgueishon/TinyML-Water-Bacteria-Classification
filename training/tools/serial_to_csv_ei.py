#!/usr/bin/env python3
import argparse
import csv
import sys
import time
from datetime import datetime
import json

try:
    import serial  # pyserial
except Exception as e:
    serial = None


REQUIRED_JSON_SCHEMA = ["ts", "temp_c", "amb_temp_c", "turb_v", "tds_v", "ph_v"]


def build_filename(prefix: str = "sensor_data") -> str:
    ts = datetime.now().strftime("%Y%m%d_%H%M%S")
    return f"{prefix}_{ts}.csv"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Read line-delimited JSON from a serial port and write an Edge Impulse–compatible CSV with a 'timestamp' column (ms since start)."
        )
    )
    parser.add_argument(
        "--port",
        required=True,
        help="Serial port (e.g., COM3, /dev/ttyUSB0, /dev/tty.SLAB_USBtoUART)",
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=115200,
        help="Baud rate (default: 115200)",
    )
    parser.add_argument(
        "--outfile",
        default=None,
        help="Output CSV path. If omitted, a timestamped filename is used.",
    )
    parser.add_argument(
        "--flush-ms",
        type=int,
        default=0,
        help=(
            "Discard all incoming data for this many milliseconds after opening the port."
        ),
    )
    parser.add_argument(
        "--duration",
        type=int,
        default=None,
        help="Stop after this many seconds of capture.",
    )
    return parser.parse_args()




def open_serial(port: str, baud: int) -> "serial.Serial":
    if serial is None:
        print("ERROR: pyserial is not installed. Install with: pip install pyserial", file=sys.stderr)
        sys.exit(1)
    try:
        ser = serial.Serial(port=port, baudrate=baud, timeout=1)
        # Give the device a moment in case opening the port triggers a reset
        time.sleep(2)
        return ser
    except serial.SerialException as e:
        print(f"ERROR: Could not open serial port '{port}': {e}", file=sys.stderr)
        sys.exit(1)


def main() -> int:
    args = parse_args()
    outfile = args.outfile or build_filename()

    ser = open_serial(args.port, args.baud)
    print(f"Opened serial port: {args.port} @ {args.baud} baud")
    print(f"Logging to: {outfile}")

    # Open CSV with newline='' for correct CSV on Windows
    with open(outfile, mode="w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        # We delay header until the first valid JSON line to validate schema.
        header_written = False
        json_columns = None
        f.flush()

        lines_written = 0
        # No CSV legacy baseline; JSON timestamps are normalized to 0ms
        opened_at = time.perf_counter()
        discard_until = (
            opened_at + (args.flush_ms / 1000.0) if args.flush_ms and args.flush_ms > 0 else None
        )
        json_t0 = None  # Baseline for EI timestamp normalization in JSON mode
        started_at = time.perf_counter()
        buf = ""
        try:
            while True:
                # Stop by duration if requested
                if args.duration is not None and (time.perf_counter() - started_at) >= args.duration:
                    print("Reached --duration; stopping.")
                    break
                # Read available bytes and assemble complete lines
                chunk = ser.read(ser.in_waiting or 1)
                if not chunk:
                    continue
                try:
                    buf += chunk.decode("utf-8", errors="ignore")
                except Exception:
                    continue

                while "\n" in buf:
                    line, buf = buf.split("\n", 1)
                    line = line.strip()
                    if not line:
                        continue

                    # Expect line-delimited JSON. Lines starting with '#' are diagnostics.
                    if line.startswith('#'):
                        continue
                    is_json_mode = (line.startswith('{') and line.endswith('}'))
                    if is_json_mode:
                        now = time.perf_counter()
                        if discard_until is not None and now < discard_until:
                            # During initial flush window, drop lines silently or with a brief tag
                            # print(f"[flush-ms] {line}")
                            continue
                        try:
                            obj = json.loads(line)
                        except json.JSONDecodeError:
                            # Skip partial/malformed JSON without spamming
                            continue
                        if not isinstance(obj, dict):
                            continue
                        # Validate schema and write header once
                        if not header_written:
                            keys = set(obj.keys())
                            required = set(REQUIRED_JSON_SCHEMA)
                            if not required.issubset(keys):
                                print(
                                    "Unsupported JSON schema; expected keys: "
                                    + ",".join(REQUIRED_JSON_SCHEMA)
                                )
                                continue
                            json_columns = REQUIRED_JSON_SCHEMA
                            header = ["timestamp"] + [c for c in json_columns if c != "ts"]
                            writer.writerow(header)
                            f.flush()
                            header_written = True

                        # Build row for the required schema
                        # Normalize timestamp to start at 0ms and output 'timestamp' header
                        ts_val = obj.get("ts", None)
                        if isinstance(ts_val, (int, float)):
                            if json_t0 is None:
                                json_t0 = ts_val
                                ts_out = 0
                            else:
                                ts_out = int(ts_val - json_t0)
                        else:
                            ts_out = 0
                        row = [ts_out] + [obj.get(k, "") for k in json_columns if k != "ts"]
                        writer.writerow(row)
                        lines_written += 1
                        # Short summary for the current schema (human-friendly console feedback)
                        summary = ", ".join(
                            f"{k}={obj.get(k, '?')}" for k in json_columns if k != "ts"
                        )
                        print(f"[n={lines_written}] ts={obj.get('ts','?')}, {summary}")

                        f.flush()
                        # Continue to process any remaining complete lines in buffer
                        continue

                    # Non-JSON input is ignored; this tool expects one JSON object per line.

        except KeyboardInterrupt:
            print("\nStopping (Ctrl+C received). Closing file and port...")
        finally:
            ser.close()
            print("Closed serial port.")

    print("Done.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
