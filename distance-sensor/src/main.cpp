#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "config.h"
#include "hcsr04.h"
#include "wifi_client.h"

unsigned long ultimoEnvioDistancia = 0;
String g_deviceKey = "";

void setup()
{
    Serial.begin(115200);

    delay(500);

    Serial.println("Iniciando sensor de distancia...");
    Serial.print("Firmware version: ");
    Serial.println(FIRMWARE_VERSION);

    iniciarHCSR04();
    conectarWiFi();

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

        g_deviceKey = registrarAlCentral(mac);

        while (g_deviceKey == "")
        {
            Serial.println("=== DISPOSITIVO NO REGISTRADO ===");
            Serial.print("MAC: ");
            Serial.println(mac);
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

    Serial.println("Listo.");
}

void loop()
{
    unsigned long tiempoActual = millis();

    if (tiempoActual - ultimoEnvioDistancia >= INTERVALO_DISTANCIA_MS)
    {
        ultimoEnvioDistancia = tiempoActual;
        enviarLecturaDistancia();
    }

    delay(10);
}
