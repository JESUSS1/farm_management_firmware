#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>

void iniciarWiFi();
bool wifiConectado();

bool enviarDatosAlServidor(const String& datos);
String enviarDatosAlServidorConRespuesta(const String& datos);

String obtenerMac();
String registrarDispositivo(const String& mac);

void iniciarServidorTCP(uint16_t puerto);
bool hayComandoTCP(String& comando);
void atenderClienteTCP();

#endif
