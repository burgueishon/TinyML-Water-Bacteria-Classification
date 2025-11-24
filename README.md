# Ocean Water Quality Classification for Bacteria Contamination Using TinyML and Sensor Fusion

**Real-time beach enterococci detection with Edge Impulse, LoRa, and Home Assistant**

[![Edge Impulse](https://img.shields.io/badge/Edge%20Impulse-Project-blue)](https://studio.edgeimpulse.com/public/829967/latest)
[![Arduino](https://img.shields.io/badge/Platform-Arduino-00979D)](https://www.arduino.cc/)
[![Home Assistant](https://img.shields.io/badge/Integration-Home%20Assistant-41BDF5)](https://www.home-assistant.io/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

<p align="center">
  <a href="https://youtu.be/I6PYruD1Y70">
    <img src="https://img.youtube.com/vi/I6PYruD1Y70/maxresdefault.jpg" alt="Demo Video" width="80%">
    <br>
    <img src="https://img.shields.io/badge/▶%20Watch%20Demo-YouTube-red?style=for-the-badge&logo=youtube">
  </a>
</p>

---

## Overview

An Edge AI system trained with Edge Impulse that classifies ocean water quality by detecting enterococci bacteria levels using sensor fusion. Built for the **Edge Impulse 2025 Hackathon**, the device performs real-time inference on an ESP32-S3, transmits classifications via LoRa to an MQTT gateway, which forwards them to a Home Assistant dashboard and responds to voice assistant queries.

**Highlights:**
- Real-time AI classification on ESP32-S3 
- Certified lab-validated dataset
- Sensor fusion: turbidity, pH, TDS, water temperature, ambient temperature
- LoRa long-range wireless transmission
- Smart home integration with voice assistant queries

---

## Technologies Used

**Hardware:** ESP32-S3 • ESP32-WROOM-32 • RA-02 LoRa • DS18B20 • SHT41 • SEN0189 • SEN0244 • SEN0161

**Platforms:** Edge Impulse Studio • Arduino IDE • Home Assistant

**Technologies:** TinyML / Edge AI • LoRa 433 MHz • MQTT • WiFi

**Languages:** C++ • Python • YAML

---

## Table of Contents

1. [The Story](#the-story)
2. [The Problem](#the-problem)
3. [Initial Idea and Why It Didn't Work](#initial-idea-and-why-it-didnt-work)
4. [The Approach I Chose](#the-approach-i-chose)
5. [Sensor Selection](#sensor-selection)
6. [Hardware Setup](#hardware-setup)
7. [Data Collection Journey](#data-collection-journey)
8. [Dataset Summary](#dataset-summary)
9. [Model Training](#model-training)
10. [Inference Implementation](#inference-implementation)
11. [Live Demo](#live-demo)
12. [Laboratory Validation](#laboratory-validation)
13. [Conclusions](#conclusions)
14. [Future Work](#future-work)
15. [Project Structure](#project-structure)
16. [Edge Impulse Project](#edge-impulse-project)
17. [Resources](#resources)

---

## The Story

When I moved to Boston, I noticed something that caught my attention: beaches and lakes frequently closing due to bacterial contamination. Enterococci for ocean beaches, E. coli for freshwater lakes. Living right in front of Revere Beach, I started wondering:

**What if there was an AI-powered device that could classify water quality based on bacteria levels using sensor fusion? One that could exist in a buoy offshore and remotely alert whether it's safe to swim, and even integrate with my smart home?**

This project explores whether such a system is feasible.

![Concept: Smart Buoy](media/diagrams/concept-buoy.png)

---

## The Problem

**Enterococci** are indicator bacteria found in the intestines of humans and animals. Their presence in ocean water signals fecal contamination that can cause gastrointestinal issues, skin infections, and respiratory problems in swimmers.

The Massachusetts Department of Public Health takes water samples **weekly** through manual collection. These samples are sent to a certified laboratory, which analyzes them and delivers results **after 24 hours or more**. If the result is safe, the next sample isn't taken until the following week. If unsafe, another sample is taken as soon as possible, and it takes **multiple consecutive unsafe samples** before a beach closure decision is made.

### Current System Limitations

1. **24-hour delay** - Results aren't available until the next day or later
2. **Weekly monitoring** - No visibility into water quality between samples
3. **Manual collection** - Requires personnel to physically visit the site

### How This Project Solves It

A device that classifies water quality in **real-time** and **remotely** addresses these limitations:

- **Real-time analysis** - No waiting for lab results
- **Continuous monitoring** - Daily or even hourly readings
- **Remote operation** - No need to send personnel for sample collection

![Problem vs Solution](media/diagrams/problem-solution-comparison.png)

---

## Initial Idea and Why It Didn't Work

My initial idea was to use the historical data published by the Massachusetts Department of Public Health for my training dataset, which is [publicly available](https://www.mass.gov/info-details/interactive-beach-water-quality-dashboard):

![MA DPH Dashboard](media/screenshots/ma-dph-all-beaches.png)

They even have data for Revere Beach, showing bacterial results across different sampling points throughout the season. The data confirms the weekly sampling pattern, and you can see how unsafe results trigger next-day re-sampling, while safe results wait another week.

![Revere Beach Data](media/screenshots/ma-dph-revere-beach.png)

But there were major limitations:

1. **No sensor correlation** - Even with historical bacteria levels, I couldn't correlate them with my sensor readings since I didn't take measurements on those days
2. **Off-season timing** - Laboratory analysis only happens during summer season, and the Edge Impulse hackathon timeline falls in the off-season, so I couldn't take samples and correlate them with new published data

---

## The Approach I Chose

I contacted **Biomarine Research Corporation**, a certified laboratory in Gloucester, Massachusetts. My approach was to collect water samples on the same days I took sensor readings, then send them to the lab for analysis.

**The benefit:** direct correlation between my sensor data and certified bacteria counts, the exact ground truth needed for training the model.

**The tradeoff:** paying for each analysis out of pocket meant working with a smaller dataset.

![Biomarine Lab](media/photos/biomarine-lab.jpg)

---

## Sensor Selection

I selected sensors that I believed could be relevant indicators for bacteria presence and experimented with the following sensor fusion approach:

### Water Temperature - DS18B20
Measures water temperature in °C via OneWire.

<img src="media/screenshots/sensor-DS18B20.png" width="50%">

### Ambient Temperature - SHT41
Measures ambient temperature in °C via I2C.

<img src="media/screenshots/sensor-SHT41.png" width="50%">

### Turbidity - SEN0189
Measures water clarity via ADC.

<img src="media/screenshots/sensor-Turbidity.png" width="50%">

### TDS - SEN0244
Measures total dissolved solids via ADC.

<img src="media/screenshots/sensor-TDS.png" width="50%">

### pH - SEN0161
Measures water acidity/alkalinity via ADC.

<img src="media/screenshots/sensor-pH.png" width="50%">

---

## Hardware Setup

### Data Collection Setup

#### LoRa Sender

ESP32-S3 connected to all sensors with LoRa transmission:

**Sensor connections:**
- DS18B20 (Water Temp) → GPIO7 (OneWire)
- SHT41 (Ambient Temp) → SDA: GPIO6, SCL: GPIO15 (I2C)
- Turbidity → GPIO4 (ADC, with 10k/10k voltage divider)
- TDS → GPIO5 (ADC)
- pH → GPIO2 (ADC)

**LoRa RA-02 connections:**
- SCK → GPIO41, MISO → GPIO39, MOSI → GPIO40
- CS → GPIO10, RST → GPIO9, DIO0 → GPIO8

![LoRa Sender Diagram](media/diagrams/lora-sender-connections.png)

#### LoRa Receiver

ESP32-WROOM-32 receives LoRa data and forwards to PC via USB serial, where a Python script generates timestamped CSVs for Edge Impulse upload.

**LoRa RA-02 connections:**
- SCK → GPIO5, MISO → GPIO19, MOSI → GPIO27
- NSS → GPIO18, RST → GPIO14, DIO0 → GPIO26

![LoRa Receiver Diagram](media/diagrams/lora-receiver-connections.png)

**Important note:** Turbidity sensor uses a 10k/10k voltage divider to avoid sending 5V directly to the ESP32 ADC.

---

## Data Collection Journey

![Drake Meme](media/photos/drake-meme-beach.png)

This was the most time-consuming part of the project. I went out **10 different days** at various times, sometimes in freezing weather, with the water even colder. Sacrifices must be made in the name of science!

Also, my setup drew some attention on more than one occasion, curious beachgoers approached to ask what I was up to.

I quickly realized that putting the remote sensor node in a buoy wasn't the best idea for a prototype, the waves at Revere Beach can be quite aggressive. For now, I collect water in a container and place the sensors inside. Perhaps in the future, a waterproof buoy with strategically arranged sensors would be really cool!

![Beach Setup](media/photos/beach-setup.gif)

### The Turbidity Sensor Disaster

During data collection, I learned a lesson: the turbidity sensor (SEN0189) probe's upper section is not waterproof. Saltwater got inside and destroyed the sensor, ruining several of my samples which had to be excluded from the dataset.

I had to purchase a replacement sensor to continue with data acquisition.

![Dead Turbidity Sensor](media/photos/turbidity-sensor-dead.jpg)

### Sample Collection Process

After finishing sensor readings each day, I would:
1. Collect ocean water in a sterile container
2. Store it in a cooler with ice
3. Ship it to the laboratory
4. Wait 24 hours or more for results

![Sample Collection Bottle](media/photos/sample-collection-bottle.jpg)
![Sample Collection Cooler](media/photos/sample-collection-cooler.jpg)
![Lab Report Example](media/screenshots/lab-report-example.png)

---

## Dataset Summary

| Sample | Date | CFU/100mL | Classification | Status |
|--------|------|-----------|----------------|--------|
| 01 | Oct 23 | 74 | SAFE | Used |
| 02 | Oct 27 | <10 | SAFE | Partial (turbidity issue) |
| 03 | Oct 28 | 41 | SAFE | Excluded (turbidity failed) |
| 04 | Oct 29 | 30 | SAFE | Excluded (turbidity failed) |
| 05 | Nov 4 | 531 | **UNSAFE** | Used |
| 06 | Nov 5 | 31 | SAFE | Used |
| 07 | Nov 6 | 10 | SAFE | Used |
| 08 | Nov 11 | 31 | SAFE | Used |
| 09 | Nov 12 | 165 | **UNSAFE** | Used |
| 10 | Nov 13 | 94 | SAFE | Used |

**Final dataset:** 36 CSV files (26 safe, 10 unsafe) from 8 valid samples

**Massachusetts threshold:** 104 CFU/100mL

---

## Model Training

With the complete dataset ready, the next step was training the classification model in Edge Impulse.

### Data Import

First, I imported the CSVs in Data Acquisition and labeled them as "safe" or "unsafe". Each CSV contains 60 readings (one per second) of the 5 sensor values, representing a complete measurement session.

![Data Acquisition](media/screenshots/ei-data-acquisition.png)

**Note on Train/Test Split:** The 67%/33% split shows a warning due to the small dataset size.

### Impulse Design

I created two experiments to compare different processing approaches:

**Experiment 1: Spectral Features**

Uses spectral analysis to extract frequency-domain features from the time-series data.

![Impulse Spectral](media/screenshots/ei-impulse-spectral.png)

**Experiment 2: Raw Data**

Feeds the raw sensor values directly into the neural network without preprocessing.

![Impulse Raw](media/screenshots/ei-impulse-raw.png)

### Generated Features

**Spectral Features**

The feature explorer shows significant overlap between safe and unsafe classes, making classification difficult.

![Features Spectral](media/screenshots/ei-features-spectral.png)

**Raw Data Features**

The feature explorer shows clearer separation between classes, suggesting this approach will perform better.

![Features Raw](media/screenshots/ei-features-raw.png)

### Training Results

**Experiment 1: Spectral Features**

![Results Spectral](media/screenshots/ei-results-spectral.png)

**Experiment 2: Raw Data**

![Results Raw](media/screenshots/ei-results-raw.png)

| Experiment | Accuracy | F1 (safe) | F1 (unsafe) | ROC AUC |
|------------|----------|-----------|-------------|---------|
| Spectral Features | 69.1% | 0.78 | 0.48 | 0.63 |
| **Raw Data** | **99.4%** | **1.00** | **0.99** | **0.99** |

Experiment 2 (Raw Data) significantly outperformed Spectral Features, achieving 99.4% accuracy with excellent precision and recall for both classes. Despite the small dataset, these results show the viability of the sensor fusion approach.

### Deployment

With Raw Data clearly outperforming, I exported the trained model as an Arduino library for ESP32 deployment.

---

## Inference Implementation

### Sensor Node (ESP32-S3)

Based on the data collection firmware, I added the Edge Impulse library and implemented inference with **rolling majority voting**:

The system keeps a sliding window of the last 5 inferences. As each new reading comes in:
1. Run inference → get classification (safe/unsafe) + confidence
2. Add result to window, removing the oldest one
3. Count votes: if 3+ inferences say "safe", output is "safe"
4. Average the confidence values of the winning class

This smooths out noise from individual readings and provides stable, reliable classifications.

![Rolling Majority Voting](media/diagrams/rolling-majority-voting.png)

The node transmits both the voted classification with confidence and all raw sensor values via LoRa.

### MQTT Gateway (ESP32-WROOM-32)

Receives LoRa packets and forwards JSON data to the MQTT broker via WiFi. Acts as a transparent bridge, no data processing, just protocol conversion.

### Home Assistant Integration

Running on a Raspberry Pi 4, Home Assistant receives the MQTT messages and displays:

- Last update timestamp
- All sensor values (temperature, turbidity, TDS, pH)
- Classification result with color coding (green = safe, red = unsafe)
- Confidence level indicator (high/medium/low)
- Unknown state when no data has been received

![Dashboard](media/screenshots/ha-dashboard.gif)

### Voice Assistant Integration

I configured my voice assistant (running on ESP32-S3-BOX with Claude) to respond to water quality queries:

![Assistant Config](media/screenshots/assistant-config.png)

---

## Live Demo

With all components ready, it was time to test the complete system.

### Setup

- Sensor node at the beach with sensors in a container of seawater
- MQTT gateway in my apartment
- Home Assistant dashboard showing real-time classification

![Live Test Setup - Sensors](media/photos/live-test-setup-sensors.jpg)
![Live Test Setup - Water](media/photos/live-test-setup-water.jpg)
![Live Test Setup - Gateway](media/photos/live-test-setup-gateway.jpg)
![Live Test Dashboard](media/photos/live-test-dashboard.jpg)

### Voice Interaction

"OK Nabu, is it safe to swim at the beach today?"

Nabu responds with the current water quality status!

*(Full interaction shown in the demo video)*

---

## Laboratory Validation

To put the system to the test, I collected one final water sample during live inference and sent it to the lab for verification.

**Results:**
- **Model prediction:** SAFE (99.6% confidence)
- **Lab result:** 20 CFU/100mL - **SAFE** (below 104 threshold)
- **Outcome:** Correct classification ✓

The model successfully predicted the water quality, matching the laboratory analysis.

![Final Lab Validation - Inference Result](media/screenshots/lab_test_inference.png)

---

## Conclusions

### What Excites Me

This project shows it's possible to measure complex variables like bacteria in water, which can't be directly detected with sensors, by using sensor fusion and machine learning to correlate measurable parameters with those hidden variables.

### Limitations

I acknowledge the limitations of a small dataset. This model isn't ready for production use. But this project demonstrates that it **is possible**, with a larger dataset, additional sensors, and environmental metadata.

### Alternative Approaches

Other approaches that could work:
- **Computer vision** - Perhaps analyzing water samples visually?
- **Remote lab replication** - Implementing the same laboratory method remotely in buoys with AI-assisted analysis?

---

## Future Work

- **Add rain sensor** - Rainfall significantly affects bacteria levels
- **Add salinity sensor** - Could improve classification accuracy
- **Migrate to LoRaWAN** - Use The Things Network (TTN) for better coverage
- **Waterproof buoy enclosure** - Enable actual ocean deployment
- **Larger dataset** - More samples across different seasons and conditions
- **Multi-class classification** - Safe / Caution / Unsafe / Closure levels
- **Regression model** - Predict actual CFU/100mL counts instead of binary classification

---

## Project Structure

```
enterococci_ei/
├── firmware/
│   ├── sensor-node/           # Production firmware (ESP32-S3 + Edge Impulse)
│   ├── mqtt-gateway/          # LoRa to MQTT bridge (ESP32-WROOM-32)
│   └── edge-impulse-library/  # Generated EI model library
├── training/
│   ├── dataset/               # Raw samples and organized CSVs
│   │   └── organized/         # Ready for Edge Impulse upload
│   ├── data-collection-firmware/
│   │   ├── lora-sender/       # Data collection transmitter
│   │   └── lora-receiver/     # Data collection receiver
│   └── tools/                 # Python scripts for CSV generation
├── home-assistant/
│   ├── configuration.yaml     # MQTT sensor configuration
│   └── dashboard.yaml         # Water quality dashboard
└── media/
    ├── photos/                # Setup and process photos
    ├── diagrams/              # Connection and architecture diagrams
    └── screenshots/           # Edge Impulse and Home Assistant screenshots
```

---

## Edge Impulse Project

**Public Project:** [https://studio.edgeimpulse.com/public/829967/latest](https://studio.edgeimpulse.com/public/829967/latest)

---

## Resources

- [Edge Impulse 2025 Hackathon](https://www.hackerearth.com/edge-impulse)
- [Edge Impulse Documentation](https://docs.edgeimpulse.com/)
- [Massachusetts Beach Water Quality Dashboard](https://www.mass.gov/info-details/interactive-beach-water-quality-dashboard)
- [Biomarine Research Corporation](http://www.biomarinelab.com/) - Certified laboratory for water analysis
- [Home Assistant MQTT Integration](https://www.home-assistant.io/integrations/mqtt/)

---

## License

MIT License - See [LICENSE](LICENSE) for details.

---

*Built for the Edge Impulse 2025 Hackathon - Edge AI Application Track*
