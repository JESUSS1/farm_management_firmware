#include <Arduino.h>
#include "config.h"
#include "rs485.h"
#include "hcsr04.h"
#include "servo_control.h"
#include "commands.h"

unsigned long ultimoEnvioDistancia = 0;
unsigned long ultimoEnvioTemperatura = 0;

void setup()
{
    Serial.begin(115200);

    Serial.println("Iniciando sistema...");
    Serial.print("Device ID: ");
    Serial.println(DEVICE_ID);
    Serial.print("Firmware version: ");
    Serial.println(FIRMWARE_VERSION);

    iniciarRS485();
    iniciarHCSR04();
    iniciarServo();

    delay(2000);

    String inicio = "EVENTO:esp32;ESTADO:iniciado;VERSION:";
    inicio += FIRMWARE_VERSION;
    enviarMensajeDispositivo(inicio);
}

void loop()
{
    unsigned long tiempoActual = millis();

    if (tiempoActual - ultimoEnvioDistancia >= INTERVALO_DISTANCIA_MS)
    {
        ultimoEnvioDistancia = tiempoActual;
        enviarLecturaDistancia();
    }

    if (tiempoActual - ultimoEnvioTemperatura >= INTERVALO_TEMPERATURA_MS)
    {
        ultimoEnvioTemperatura = tiempoActual;
        enviarLecturaTemperatura();
    }

    if (Serial.available())
    {
        String orden = Serial.readStringUntil('\n');
        procesarOrden(orden);
    }

    if (hayDatosRS485())
    {
        String ordenRS485 = leerRS485();

        Serial.print("Orden RS485: ");
        Serial.println(ordenRS485);

        procesarOrden(ordenRS485);
    }

    delay(10);
}