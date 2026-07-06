#include <Arduino.h>
#include "config.h"
#include "rs485.h"

HardwareSerial RS485Serial(2);

// LOW = escuchar datos
void rs485Recibir()
{
    digitalWrite(RS485_DIR_PIN, LOW);
}

// HIGH = enviar datos
void rs485Transmitir()
{
    digitalWrite(RS485_DIR_PIN, HIGH);
}

void iniciarRS485()
{
    pinMode(RS485_DIR_PIN, OUTPUT);
    rs485Recibir();

    RS485Serial.begin(9600, SERIAL_8N1, RS485_RX_PIN, RS485_TX_PIN);
}

// Cambia a modo transmisión, envía mensaje y vuelve a recibir
void enviarRS485(String mensaje)
{
    rs485Transmitir();
    delay(2);

    RS485Serial.println(mensaje);
    RS485Serial.flush();

    delay(2);
    rs485Recibir();
}

// Agrega DEVICE_ID al inicio de cada mensaje
void enviarMensajeDispositivo(String mensaje)
{
    String mensajeFinal = "DEVICE:";
    mensajeFinal += DEVICE_ID;
    mensajeFinal += ";";
    mensajeFinal += mensaje;

    enviarRS485(mensajeFinal);
}

// Envía lecturas con formato estructurado
void enviarLecturaSensor(String sensor, String variable, float valor, String unidad)
{
    String mensaje = "SENSOR:";
    mensaje += sensor;
    mensaje += ";VARIABLE:";
    mensaje += variable;
    mensaje += ";VALOR:";
    mensaje += String(valor, 2);
    mensaje += ";UNIDAD:";
    mensaje += unidad;
    mensaje += ";VERSION:";
    mensaje += FIRMWARE_VERSION;

    enviarMensajeDispositivo(mensaje);
}

bool hayDatosRS485()
{
    return RS485Serial.available();
}

String leerRS485()
{
    return RS485Serial.readStringUntil('\n');
}