#ifndef WIFI_CLIENT_H
#define WIFI_CLIENT_H

#include <Arduino.h>

void conectarWiFi();
bool enviarAlCentral(const String& datos);
bool enviarMultiplesAlCentral(const String& datos1, const String& datos2);
String registrarAlCentral(const String& mac);

#endif
