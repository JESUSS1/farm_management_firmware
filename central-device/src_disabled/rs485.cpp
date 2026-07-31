#include <Arduino.h>
#include "config.h"
#include "rs485.h"
#include "wifi_manager.h"

extern String g_deviceKey;

HardwareSerial RS485Serial(2);

void rs485Recibir()
{
    digitalWrite(RS485_DIR_PIN, LOW);
}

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

void enviarRS485(String mensaje)
{
    rs485Transmitir();
    delay(2);

    RS485Serial.println(mensaje);
    RS485Serial.flush();

    delay(2);
    rs485Recibir();
}

void enviarMensajeDispositivo(String mensaje)
{
    String deviceId = (g_deviceKey != "") ? g_deviceKey : DEVICE_ID;
    String mensajeFinal = "DEVICE:";
    mensajeFinal += deviceId;
    mensajeFinal += ";";
    mensajeFinal += mensaje;

    enviarRS485(mensajeFinal);
    enviarDatosAlServidor(mensajeFinal);
}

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
