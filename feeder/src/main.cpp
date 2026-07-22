#include <Arduino.h>
#include <WiFi.h>

const char *ssid = "WIFI_CASA_2_2.4G";
const char *password = "41416983";

WiFiServer server(5000);

#define LED_PIN 23

void setup()
{
    Serial.begin(115200);

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    WiFi.begin(ssid, password);

    Serial.print("Conectando");

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println(WiFi.localIP());

    server.begin();
}

void loop()
{
    WiFiClient client = server.available();

    if (!client)
        return;

    while (client.connected())
    {
        if (client.available())
        {
            String comando = client.readStringUntil('\n');
            comando.trim();

            Serial.println(comando);

            if (comando == "LED_ON")
            {
                digitalWrite(LED_PIN, HIGH);
            }

            if (comando == "LED_OFF")
            {
                digitalWrite(LED_PIN, LOW);
            }
        }
    }

    client.stop();
}