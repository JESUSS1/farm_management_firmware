#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "config.h"
#include "commands.h"
#include "wifi_manager.h"

WiFiServer tcpServer(SENSOR_TCP_PORT);
WiFiClient tcpClientServidor;

void iniciarWiFi()
{
    WiFi.mode(WIFI_STA);
    esp_wifi_set_max_tx_power(WIFI_TX_POWER);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Conectando a WiFi");

    int wifi_intentos = 0;
    while (WiFi.status() != WL_CONNECTED && wifi_intentos < 20)
    {
        delay(500);
        Serial.print(".");
        wifi_intentos++;
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("=================================");
        Serial.println("WiFi conectado");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        Serial.print("MAC: ");
        Serial.println(WiFi.macAddress());
        Serial.println("=================================");
    }
    else
    {
        Serial.println("ERROR: WiFi no disponible, continuando sin conexion");
    }
}

bool wifiConectado()
{
    return WiFi.status() == WL_CONNECTED;
}

bool enviarDatosAlServidor(const String& datos)
{
    if (!wifiConectado())
    {
        Serial.println("WiFi no conectado, no se puede enviar");
        return false;
    }

    WiFiClient client;

    if (!client.connect(SERVICE_HOST, WIFI_SERVER_PORT))
    {
        Serial.print("Error conectando al servidor ");
        Serial.print(SERVICE_HOST);
        Serial.print(":");
        Serial.println(WIFI_SERVER_PORT);
        return false;
    }

    client.println(datos);
    client.flush();
    client.stop();

    Serial.print("[TCP] Enviado a ");
    Serial.print(SERVICE_HOST);
    Serial.print(":");
    Serial.print(WIFI_SERVER_PORT);
    Serial.print(" <- ");
    Serial.println(datos);

    return true;
}

String enviarDatosAlServidorConRespuesta(const String& datos)
{
    if (!wifiConectado())
    {
        Serial.println("WiFi no conectado, no se puede enviar");
        return "";
    }

    WiFiClient client;

    if (!client.connect(SERVICE_HOST, WIFI_SERVER_PORT))
    {
        Serial.print("Error conectando al servidor ");
        Serial.print(SERVICE_HOST);
        Serial.print(":");
        Serial.println(WIFI_SERVER_PORT);
        return "";
    }

    client.println(datos);
    client.flush();

    unsigned long timeout = millis() + 5000;

    while (!client.available() && millis() < timeout)
    {
        delay(10);
    }

    String respuesta = "";

    if (client.available())
    {
        respuesta = client.readStringUntil('\n');
        respuesta.trim();
    }

    client.stop();

    Serial.print("[TCP] Enviado a ");
    Serial.print(SERVICE_HOST);
    Serial.print(":");
    Serial.print(WIFI_SERVER_PORT);
    Serial.print(" <- ");
    Serial.println(datos);

    if (respuesta.length() > 0)
    {
        Serial.print("[TCP] Respuesta: ");
        Serial.println(respuesta);
    }

    return respuesta;
}

String obtenerMac()
{
    return WiFi.macAddress();
}

String registrarDispositivo(const String& mac)
{
    WiFiClient client;

    for (int i = 0; i < 3; i++)
    {
        if (!client.connect(SERVICE_HOST, WIFI_SERVER_PORT))
        {
            Serial.print("Error conectando al servicio para registro (intento ");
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
                Serial.print("Device Key obtenido: ");
                Serial.println(key);
                return key;
            }

            Serial.print("Respuesta inesperada del servicio: ");
            Serial.println(resp);
            return "";
        }

        client.stop();
    }

    return "";
}

void iniciarServidorTCP(uint16_t puerto)
{
    tcpServer.begin(puerto);
    Serial.print("Servidor TCP iniciado en puerto ");
    Serial.println(puerto);
}

bool hayComandoTCP(String& comando)
{
    WiFiClient client = tcpServer.available();

    if (!client)
    {
        return false;
    }

    while (client.connected() && client.available())
    {
        comando = client.readStringUntil('\n');
        comando.trim();

        Serial.print("[TCP] Comando recibido: ");
        Serial.println(comando);
    }

    client.stop();
    return comando.length() > 0;
}

void atenderClienteTCP()
{
    WiFiClient client = tcpServer.available();

    if (!client)
    {
        return;
    }

    String childIP = client.remoteIP().toString();

    while (client.connected() || client.available())
    {
        if (client.available())
        {
            String comando = client.readStringUntil('\n');
            comando.trim();

            if (comando.length() > 0)
            {
                Serial.print("[TCP] Recibido de ");
                Serial.print(childIP);
                Serial.print(": ");
                Serial.println(comando);

                if (comando.startsWith("CHILD_DEVICE:"))
                {
                    String key = obtenerValor(comando, "CHILD_DEVICE");
                    if (key != "")
                    {
                        childIPs[key] = childIP;
                        Serial.print("[TRACK] Child registrado: ");
                        Serial.print(key);
                        Serial.print(" -> ");
                        Serial.println(childIP);
                    }
                }

                String respuesta = procesarOrden(comando);

                if (respuesta.startsWith("DEVICE_KEY:"))
                {
                    String newKey = respuesta.substring(11);
                    newKey.trim();
                    if (newKey != "")
                    {
                        childIPs[newKey] = childIP;
                        Serial.print("[TRACK] Child registrado (via REGISTER_MAC): ");
                        Serial.print(newKey);
                        Serial.print(" -> ");
                        Serial.println(childIP);
                    }
                }

                if (respuesta.length() > 0)
                {
                    Serial.print("[TCP] Respondiendo: ");
                    Serial.println(respuesta);
                    client.println(respuesta);
                }
            }
        }

        delay(1);
    }

    client.stop();
    Serial.println("[TCP] Conexion cerrada");
}
