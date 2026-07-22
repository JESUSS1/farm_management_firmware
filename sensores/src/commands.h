#ifndef COMMANDS_H
#define COMMANDS_H

#include <Arduino.h>

String obtenerValor(String mensaje, String clave);
bool ordenEsParaEsteDispositivo(String target);
void ejecutarOrden(String orden);
void procesarOrden(String mensaje);

#endif