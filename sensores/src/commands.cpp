#include <Arduino.h>
#include "config.h"
#include "commands.h"
#include "servo_control.h"
#include "rs485.h"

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

    String deviceActual = DEVICE_ID;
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

    if (orden == "ABRIR" || orden == "OPEN" || orden == "ON" || orden == "TRUE" || orden == "1")
    {
        abrirServo();
    }
    else if (orden == "CERRAR" || orden == "CLOSE" || orden == "OFF" || orden == "FALSE" || orden == "0")
    {
        cerrarServo();
    }
    else if (orden == "STATUS" || orden == "ESTADO")
    {
        if (obtenerEstadoServo())
        {
            enviarMensajeDispositivo("STATUS:servo;ESTADO:abierto");
        }
        else
        {
            enviarMensajeDispositivo("STATUS:servo;ESTADO:cerrado");
        }
    }
    else
    {
        Serial.print("Orden desconocida: ");
        Serial.println(orden);

        enviarMensajeDispositivo("ERROR:orden_desconocida");
    }
}

void procesarOrden(String mensaje)
{
    mensaje.trim();

    if (mensaje.indexOf("TARGET:") == -1)
    {
        ejecutarOrden(mensaje);
        return;
    }

    String target = obtenerValor(mensaje, "TARGET");
    String orden = obtenerValor(mensaje, "ORDEN");

    if (target == "" || orden == "")
    {
        enviarMensajeDispositivo("ERROR:formato_orden_invalido");
        return;
    }

    if (ordenEsParaEsteDispositivo(target))
    {
        Serial.print("Orden aceptada para este dispositivo: ");
        Serial.println(orden);

        ejecutarOrden(orden);
    }
    else
    {
        Serial.println("Orden ignorada: no es para este dispositivo");
    }
}