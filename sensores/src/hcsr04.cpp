#include <Arduino.h>
#include "config.h"
#include "hcsr04.h"
#include "rs485.h"

void iniciarHCSR04()
{
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);
}

// Retorna distancia en cm.
// Retorna -1 si no hubo respuesta.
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

    if (distance < 0)
    {
        Serial.println("Sin respuesta del sensor");
        enviarMensajeDispositivo("SENSOR:hc_sr04_1;VARIABLE:distancia;ERROR:sin_respuesta");
    }
    else
    {
        Serial.print("Distancia: ");
        Serial.print(distance);
        Serial.println(" cm");

        enviarLecturaSensor("hc_sr04_1", "distancia", distance, "cm");
    }
}

// Preparado para cuando agregues el DHT22
void enviarLecturaTemperatura()
{
    // Pendiente: aquí se leerá temperatura/humedad real del DHT22.
}