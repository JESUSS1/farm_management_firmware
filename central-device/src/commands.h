#ifndef COMMANDS_H
#define COMMANDS_H

#include <Arduino.h>
#include <map>

extern std::map<String, String> childIPs;

String obtenerValor(String mensaje, String clave);
bool ordenEsParaEsteDispositivo(String target);
void ejecutarOrden(String orden);
String procesarOrden(String mensaje);
void reenviarAChild(const String& target, const String& orden);

#endif
