#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "config.h"
#include "wifi_client.h"

void conectarWiFi()
{
    WiFi.mode(WIFI_STA);
    esp_wifi_set_max_tx_power(WIFI_TX_POWER);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Conectando a WiFi");

    int intentos = 0;
    while (WiFi.status() != WL_CONNECTED && intentos < 20)
    {
        delay(500);
        Serial.print(".");
        intentos++;
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("WiFi conectado");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println("ERROR: WiFi no disponible");
    }
}

bool enviarAlCentral(const String& datos)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("WiFi no conectado, no se puede enviar");
        return false;
    }

    WiFiClient client;

    if (!client.connect(CENTRAL_HOST, CENTRAL_PORT))
    {
        Serial.print("Error conectando al central ");
        Serial.print(CENTRAL_HOST);
        Serial.print(":");
        Serial.println(CENTRAL_PORT);
        return false;
    }

    client.println(datos);
    client.flush();
    client.stop();

    return true;
}

bool enviarMultiplesAlCentral(const String& datos1, const String& datos2)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("WiFi no conectado, no se puede enviar");
        return false;
    }

    WiFiClient client;

    if (!client.connect(CENTRAL_HOST, CENTRAL_PORT))
    {
        Serial.print("Error conectando al central ");
        Serial.print(CENTRAL_HOST);
        Serial.print(":");
        Serial.println(CENTRAL_PORT);
        return false;
    }

    client.println(datos1);
    client.println(datos2);
    client.flush();
    client.stop();

    return true;
}

String registrarAlCentral(const String& mac)
{
    WiFiClient client;

    for (int i = 0; i < 3; i++)
    {
        if (!client.connect(CENTRAL_HOST, CENTRAL_PORT))
        {
            Serial.print("Error conectando al central para registro (intento ");
            Serial.print(i + 1);
            Serial.println(")");
            delay(2000);
            continue;
        }

        client.println("REGISTER_MAC:" + mac + ";");

        unsigned long timeout = millis() + 5000;

        while (!client.available() && millis() < timeout)
        {
            delay(10);
        }

        if (client.available())
        {
            String resp = client.readStringUntil('\n');
            resp.trim();
            client.stop();

            if (resp.startsWith("DEVICE_KEY:"))
            {
                String key = resp.substring(11);
                key.trim();
                if (key.endsWith(";")) key.remove(key.length() - 1);
                Serial.print("Device Key obtenido: ");
                Serial.println(key);
                return key;
            }

            Serial.print("Respuesta inesperada: ");
            Serial.println(resp);
            return "";
        }

        client.stop();
    }

    return "";
}
