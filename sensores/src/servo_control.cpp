#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"
#include "servo_control.h"
#include "rs485.h"

Servo servoAlimentador;
bool servoAbierto = false;

void iniciarServo()
{
    servoAlimentador.setPeriodHertz(50);
    servoAlimentador.attach(SERVO_PIN, 500, 2400);

    cerrarServo();
}

void abrirServo()
{
    servoAlimentador.write(SERVO_ABIERTO);
    servoAbierto = true;

    Serial.println("SERVO ABIERTO");
    enviarMensajeDispositivo("EVENTO:servo;ESTADO:abierto");
}

void cerrarServo()
{
    servoAlimentador.write(SERVO_CERRADO);
    servoAbierto = false;

    Serial.println("SERVO CERRADO");
    enviarMensajeDispositivo("EVENTO:servo;ESTADO:cerrado");
}

bool obtenerEstadoServo()
{
    return servoAbierto;
}