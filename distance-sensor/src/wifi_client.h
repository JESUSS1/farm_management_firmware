#ifndef WIFI_CLIENT_H
#define WIFI_CLIENT_H

#include <Arduino.h>

void conectarWiFi();
bool enviarAlCentral(const String& datos);
String registrarAlCentral(const String& mac);

#endif
