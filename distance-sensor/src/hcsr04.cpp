#include <Arduino.h>
#include "config.h"
#include "hcsr04.h"
#include "wifi_client.h"

extern String g_deviceKey;

void iniciarHCSR04()
{
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);
}

float medirDistancia()
{
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(5);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);

    if (duration == 0)
    {
        return -1;
    }

    return duration * 0.0343 / 2;
}

void enviarLecturaDistancia()
{
    float distance = medirDistancia();

    String trama = "CHILD_DEVICE:" + g_deviceKey + ";VARIABLE:distancia;";

    if (distance < 0)
    {
        trama += "ERROR:sin_respuesta";
        Serial.println("Sin respuesta del sensor");
    }
    else
    {
        trama += "VALOR:";
        trama += String(distance, 2);
        trama += ";UNIDAD:cm;VERSION:";
        trama += FIRMWARE_VERSION;

        Serial.print("Distancia: ");
        Serial.print(distance);
        Serial.println(" cm");
    }

    enviarAlCentral(trama);
}
