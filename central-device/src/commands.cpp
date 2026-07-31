#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "commands.h"
#include "wifi_manager.h"

extern String g_deviceKey;

std::map<String, String> childIPs;

String obtenerValor(String mensaje, String clave)
{
    mensaje.trim();
    clave += ":";

    int inicio = mensaje.indexOf(clave);

    if (inicio == -1)
    {
        return "";
    }

    inicio += clave.length();

    int fin = mensaje.indexOf(";", inicio);

    if (fin == -1)
    {
        fin = mensaje.length();
    }

    String valor = mensaje.substring(inicio, fin);
    valor.trim();

    return valor;
}

bool ordenEsParaEsteDispositivo(String target)
{
    target.trim();
    target.toUpperCase();

    String deviceActual = (g_deviceKey != "") ? g_deviceKey : DEVICE_ID;
    deviceActual.toUpperCase();

    if (target == "TODOS" || target == "ALL")
    {
        return true;
    }

    int posicion = 0;

    while (true)
    {
        int coma = target.indexOf(",", posicion);
        String item;

        if (coma == -1)
        {
            item = target.substring(posicion);
        }
        else
        {
            item = target.substring(posicion, coma);
        }

        item.trim();

        if (item == deviceActual)
        {
            return true;
        }

        if (coma == -1)
        {
            break;
        }

        posicion = coma + 1;
    }

    return false;
}

void ejecutarOrden(String orden)
{
    orden.trim();
    orden.toUpperCase();

    if (orden == "STATUS" || orden == "ESTADO")
    {
        enviarDatosAlServidor("DEVICE:" + g_deviceKey + ";STATUS:ok");
    }
    else
    {
        Serial.print("Orden desconocida: ");
        Serial.println(orden);

        enviarDatosAlServidor("DEVICE:" + g_deviceKey + ";ERROR:orden_desconocida");
    }
}

String procesarOrden(String mensaje)
{
    mensaje.trim();

    if (mensaje.startsWith("REGISTER_MAC:"))
    {
        String trama = "PARENT_DEVICE:" + g_deviceKey + ";" + mensaje;
        String respuesta = enviarDatosAlServidorConRespuesta(trama);
        return respuesta;
    }

    if (mensaje.startsWith("CHILD_DEVICE:"))
    {
        String trama = "PARENT_DEVICE:" + g_deviceKey + ";" + mensaje;
        enviarDatosAlServidor(trama);
        return "";
    }

    if (mensaje.startsWith("SENSOR:"))
    {
        enviarDatosAlServidor("DEVICE:" + g_deviceKey + ";" + mensaje);
        return "";
    }

    if (mensaje.indexOf("TARGET:") == -1)
    {
        ejecutarOrden(mensaje);
        return "";
    }

    String target = obtenerValor(mensaje, "TARGET");
    String orden = obtenerValor(mensaje, "ORDEN");

    if (target == "" || orden == "")
    {
        enviarDatosAlServidor("DEVICE:" + g_deviceKey + ";ERROR:formato_orden_invalido");
        return "";
    }

    if (ordenEsParaEsteDispositivo(target))
    {
        Serial.print("Orden aceptada para este dispositivo: ");
        Serial.println(orden);
        ejecutarOrden(orden);
    }
    else
    {
        reenviarAChild(target, orden);
    }

    return "";
}

void reenviarAChild(const String& target, const String& orden)
{
    auto it = childIPs.find(target);

    if (it == childIPs.end())
    {
        Serial.print("[FORWARD] Child no encontrado: ");
        Serial.println(target);
        enviarDatosAlServidor("DEVICE:" + g_deviceKey + ";ERROR:child_no_encontrado;" + target);
        return;
    }

    WiFiClient childClient;

    if (!childClient.connect(it->second.c_str(), 5002))
    {
        Serial.print("[FORWARD] Error conectando a ");
        Serial.print(it->second.c_str());
        Serial.print(" para ");
        Serial.println(target);
        enviarDatosAlServidor("DEVICE:" + g_deviceKey + ";ERROR:forward_fallo;" + target);
        return;
    }

    childClient.println(orden);
    childClient.flush();
    childClient.stop();

    Serial.print("[FORWARD] ");
    Serial.print(orden);
    Serial.print(" reenviado a ");
    Serial.print(it->second.c_str());
    Serial.print(" (");
    Serial.print(target);
    Serial.println(")");
}
