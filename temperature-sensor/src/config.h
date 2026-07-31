#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// WiFi
const char *const WIFI_SSID = "WIFI_CASA_2_2.4G";
const char *const WIFI_PASSWORD = "41416983";
#define WIFI_TX_POWER WIFI_POWER_8_5dBm

// Central device (parent)
#define CENTRAL_HOST "192.168.0.112"
#define CENTRAL_PORT 5001

// OLED I2C
#define SDA_PIN 5
#define SCL_PIN 6

// Firmware
#define FIRMWARE_VERSION "0.1.0"

// DHT22
#define DHTPIN 3
#define DHTTYPE DHT22
#define LECTURA_INTERVALO_MS 30000

#endif