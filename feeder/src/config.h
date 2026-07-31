#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// WiFi
const char *const WIFI_SSID = "WIFI_CASA_2_2.4G";
const char *const WIFI_PASSWORD = "41416983";
#define WIFI_TX_POWER WIFI_POWER_19_5dBm

// Central device (parent)
#define CENTRAL_HOST "192.168.0.112"
#define CENTRAL_PORT 5001

// Firmware
#define FIRMWARE_VERSION "1.0.0"

#endif