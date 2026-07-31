#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "config.h"
#include "commands.h"
#include "wifi_manager.h"

String g_deviceKey = "";

void setup()
{
    Serial.begin(115200);

    Serial.println("Iniciando central device...");
    Serial.print("Firmware version: ");
    Serial.println(FIRMWARE_VERSION);

    iniciarWiFi();
    iniciarServidorTCP(SENSOR_TCP_PORT);

    Preferences preferences;
    preferences.begin("farm", false);
    g_deviceKey = preferences.getString("device_key", "");
    preferences.end();

    if (g_deviceKey == "")
    {
        String mac = obtenerMac();
        Serial.println("=== REGISTRO ===");
        Serial.print("MAC: ");
        Serial.println(mac);
        g_deviceKey = registrarDispositivo(mac);

        while (g_deviceKey == "")
        {
            Serial.println("=== DISPOSITIVO NO REGISTRADO ===");
            Serial.print("MAC: ");
            Serial.println(mac);
            Serial.println("Agrega esta MAC a la BD y espera a que se registre automaticamente.");
            Serial.println("Reintentando en 60s...");

            delay(60000);
            g_deviceKey = registrarDispositivo(mac);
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

    delay(2000);

    String inicio = "EVENTO:central;ESTADO:iniciado;VERSION:";
    inicio += FIRMWARE_VERSION;
    enviarDatosAlServidor("DEVICE:" + g_deviceKey + ";" + inicio);
}

void loop()
{
    if (Serial.available())
    {
        String orden = Serial.readStringUntil('\n');
        orden.trim();

        if (orden.length() > 0)
        {
            String respuesta = procesarOrden(orden);

            if (respuesta.length() > 0)
            {
                Serial.println(respuesta);
            }
        }
    }

    atenderClienteTCP();

    delay(10);
}
