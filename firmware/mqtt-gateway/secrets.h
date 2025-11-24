#pragma once

// MQTT Gateway Credentials Template
// ⚠️ IMPORTANT: Replace these placeholder values with your actual credentials before building!
// Do not commit real secrets to public repositories.

// WiFi credentials - CHANGE THESE
#define WIFI_SSID     "YOUR_WIFI_SSID"      // Your WiFi network name
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"  // Your WiFi password

// MQTT broker settings - CHANGE THESE
#define MQTT_HOST     "192.168.1.100"  // IP or hostname of your MQTT broker
#define MQTT_PORT     1883             // Default MQTT port (1883 for TCP)
#define MQTT_USERNAME ""               // MQTT username (leave empty if no auth)
#define MQTT_PASSWORD ""               // MQTT password (leave empty if no auth)

// MQTT client identity and topics
#define MQTT_CLIENT_ID_PREFIX "ei-mqtt-gw-"
#define MQTT_TOPIC_RAW        "sensors/water/raw"     // Raw JSON payload topic
#define MQTT_TOPIC_AVAIL      "sensors/water/status"  // Availability (online/offline)

// Optional: tune reconnect delays (ms)
#define WIFI_RETRY_DELAY_MS 2000
#define MQTT_RETRY_DELAY_MS 2000

