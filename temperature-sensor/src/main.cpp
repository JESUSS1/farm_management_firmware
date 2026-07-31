#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#include "config.h"
#include "wifi_client.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastReadTime = 0;
int lecturasExitosas = 0;
int lecturasFallidas = 0;

String g_deviceKey = "";

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println();
    Serial.println("=================================");
    Serial.println("   SENSOR DHT22 + OLED + WiFi");
    Serial.println("=================================");

    dht.begin();
    Wire.begin(SDA_PIN, SCL_PIN);

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        Serial.println("Error al iniciar OLED");

        while (true)
        {
            delay(1000);
        }
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(10, 20);
    display.println("INICIANDO");
    display.display();

    delay(2000);

    Serial.println("OLED iniciada correctamente.");
    Serial.print("Firmware version: ");
    Serial.println(FIRMWARE_VERSION);

    conectarWiFi();

    Serial.print("MAC: ");
    Serial.println(WiFi.macAddress());

    Preferences preferences;
    preferences.begin("farm", false);
    g_deviceKey = preferences.getString("device_key", "");
    preferences.end();

    if (g_deviceKey == "")
    {
        String mac = WiFi.macAddress();
        Serial.println("=== REGISTRO ===");
        Serial.print("MAC: ");
        Serial.println(mac);

        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.println("REGISTRANDO...");
        display.setCursor(0, 20);
        display.println(mac);
        display.display();

        g_deviceKey = registrarAlCentral(mac);

        while (g_deviceKey == "")
        {
            Serial.println("=== DISPOSITIVO NO REGISTRADO ===");
            Serial.print("MAC: ");
            Serial.println(mac);

            display.clearDisplay();
            display.setTextSize(1);
            display.setCursor(0, 0);
            display.println("NO REGISTRADO");
            display.setCursor(0, 20);
            display.println(mac);
            display.display();

            Serial.println("Reintentando en 60s...");

            delay(60000);
            g_deviceKey = registrarAlCentral(mac);
        }

        preferences.begin("farm", false);
        preferences.putString("device_key", g_deviceKey);
        preferences.end();
        Serial.print("Device Key guardado en NVS: ");
        Serial.println(g_deviceKey);
    }
    else
    {
        Serial.print("Device Key desde NVS: ");
        Serial.println(g_deviceKey);
    }
}

void loop()
{
    unsigned long currentMillis = millis();

    if (currentMillis - lastReadTime >= LECTURA_INTERVALO_MS)
    {
        lastReadTime = currentMillis;

        float humedad = dht.readHumidity();
        float temperatura = dht.readTemperature();

        if (isnan(humedad) || isnan(temperatura))
        {
            lecturasFallidas++;
            Serial.println("Error leyendo DHT22");

            display.clearDisplay();
            display.setTextSize(2);
            display.setCursor(10, 10);
            display.println("ERROR");
            display.setTextSize(1);
            display.setCursor(0, 40);
            display.println("No se pudo leer");
            display.println("el DHT22");
            display.display();

            return;
        }

        lecturasExitosas++;

        Serial.print("Temperatura: ");
        Serial.print(temperatura);
        Serial.print(" °C   Humedad: ");
        Serial.print(humedad);
        Serial.println(" %");

        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.println("ESP32-C3 SuperMini");
        display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
        display.setTextSize(2);
        display.setCursor(0, 18);
        display.print("T:");
        display.print(temperatura, 1);
        display.print("C");
        display.setCursor(0, 44);
        display.print("H:");
        display.print(humedad, 1);
        display.print("%");
        display.display();

        if (g_deviceKey != "")
        {
            String tramaTemp = "CHILD_DEVICE:" + g_deviceKey + ";VARIABLE:temperatura;VALOR:";
            tramaTemp += String(temperatura, 2);
            tramaTemp += ";UNIDAD:\u00B0C;VERSION:";
            tramaTemp += FIRMWARE_VERSION;

            String tramaHum = "CHILD_DEVICE:" + g_deviceKey + ";VARIABLE:humedad;VALOR:";
            tramaHum += String(humedad, 2);
            tramaHum += ";UNIDAD:%;VERSION:";
            tramaHum += FIRMWARE_VERSION;

            enviarMultiplesAlCentral(tramaTemp, tramaHum);
        }
    }

    delay(100);
}