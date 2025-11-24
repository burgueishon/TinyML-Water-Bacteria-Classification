# Training Dataset

## Overview

Sensor data collected from Revere Beach, Massachusetts for enterococci bacteria detection. Contains raw samples and organized data ready for Edge Impulse upload.

## Collection Details

- **Location:** Revere Beach, MA
- **Period:** October 23 - November 13, 2025
- **Laboratory:** Biomarine Inc. (Gloucester, MA)
- **Test Method:** IDEXX Enterolert (MPN - Most Probable Number)
- **Regulatory Threshold:** 104 CFU/100mL (Massachusetts Department of Public Health)

## Hardware

**Sensor Node:**
- Microcontroller: ESP32-S3
- Communication: LoRa 433 MHz (RA-02 module)
- Sensors:
  - DS18B20: Water temperature (°C)
  - SHT41: Ambient temperature (°C)
  - SEN0189: Turbidity (voltage)
  - SEN0244: TDS - Total Dissolved Solids (voltage)
  - SEN0161: pH level (voltage)

**Data Acquisition:**
- Sampling rate: 1 Hz (1 reading per second)
- Duration: ~5 minutes per CSV file
- Processing: 30-sample median filter on analog sensors
- Transmission: LoRa → Serial → CSV

## Directory Structure

```
dataset/
├── sample_01/ to sample_10/   # Raw captured data (archive)
├── organized/                  # Ready for Edge Impulse upload
│   ├── safe/                   # 26 CSV files
│   └── unsafe/                 # 10 CSV files
└── README.md
```

## Dataset Summary

### 10 Water Samples

| Sample ID | Date | CFU/100mL | Classification | Files | Status |
|-----------|------|-----------|----------------|-------|--------|
| sample_01 | Oct 23 | 74 | SAFE | 5 CSVs | Used |
| sample_02 | Oct 27 | <10 | SAFE | 5 CSVs | File 1 only (turbidity issue) |
| sample_03 | Oct 28 | 41 | SAFE | 6 CSVs | Excluded (turbidity failed) |
| sample_04 | Oct 29 | 30 | SAFE | 6 CSVs | Excluded (turbidity failed) |
| sample_05 | Nov 4 | 531 | **UNSAFE** | 5 CSVs | Used |
| sample_06 | Nov 5 | 31 | SAFE | 5 CSVs | Used |
| sample_07 | Nov 6 | 10 | SAFE | 5 CSVs | Used |
| sample_08 | Nov 11 | 31 | SAFE | 5 CSVs | Used |
| sample_09 | Nov 12 | 165 | **UNSAFE** | 5 CSVs | Used |
| sample_10 | Nov 13 | 94 | SAFE | 5 CSVs | Used |

### Organized Data

Files in `organized/` are ready for Edge Impulse upload:
- **Total:** 36 CSV files (from 8 valid samples)
- **SAFE:** 26 files (72%)
- **UNSAFE:** 10 files (28%)
- **Naming:** `{label}.{sample}_{n}.csv` (e.g., `safe.sample_01_1.csv`)

## CSV File Format

```csv
timestamp,temp_c,amb_temp_c,turb_v,tds_v,ph_v
0,12.25,14.34,4.174,2.384,1.768
1000,12.31,14.37,4.178,2.386,1.746
2000,12.31,14.39,4.174,2.384,1.716
...
```

**Columns:**
- `timestamp`: Milliseconds since measurement start (0, 1000, 2000, ...)
- `temp_c`: Water temperature (°C)
- `amb_temp_c`: Ambient air temperature (°C)
- `turb_v`: Turbidity sensor voltage (V)
- `tds_v`: TDS sensor voltage (V)
- `ph_v`: pH sensor voltage (V)

**Typical file:** ~300 rows = 5 minutes @ 1 Hz

## Data Quality Notes

### Sample 02 - Partial Turbidity Failure
- Turbidity sensor failed after first CSV file
- Only file 1 used for training

### Sample 03 - Complete Turbidity Failure
- Turbidity sensor malfunction across all files
- Values: ~0.7V instead of expected ~4.2V
- All files excluded

### Sample 04 - Complete Turbidity Failure
- Turbidity readings unreliable
- All files excluded

## Laboratory Reports

Each sample includes a PDF lab report:
- Filename: `LAB_TEST_XX.pdf`
- Method: IDEXX Enterolert
- Units: CFU/100mL or MPN/100mL

## Edge Impulse Upload

1. Go to Edge Impulse Studio → Data Acquisition → Upload data
2. Upload files from `organized/safe/` with label "safe"
3. Upload files from `organized/unsafe/` with label "unsafe"
4. Edge Impulse auto-detects 1 Hz sampling rate

---

*Data collected for Edge Impulse enterococci detection project - November 2025*
