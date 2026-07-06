#ifndef RS485_H
#define RS485_H

#include <Arduino.h>

void iniciarRS485();
void rs485Recibir();
void rs485Transmitir();

bool hayDatosRS485();
String leerRS485();

void enviarRS485(String mensaje);
void enviarMensajeDispositivo(String mensaje);
void enviarLecturaSensor(String sensor, String variable, float valor, String unidad);

#endif