#include <Arduino.h>    // Librería base de Arduino
#include <ESP32Servo.h> // Librería para controlar servos en ESP32

// ======================================================
// IDENTIFICACIÓN DEL DISPOSITIVO
// ======================================================
#define DEVICE_ID "esp32_feeder_01"
#define FIRMWARE_VERSION "0.1.0"

// ======================================================
// CONFIGURACIÓN DE TIEMPOS DE ENVÍO
// ======================================================
#define INTERVALO_DISTANCIA_MS 10000   // Enviar distancia cada 10 segundos
#define INTERVALO_TEMPERATURA_MS 60000 // Enviar temperatura cada 60 segundos

// ======================================================
// CONFIGURACIÓN DE PINES - SENSOR HC-SR04
// ======================================================
// ECHO: recibe el pulso reflejado
// TRIG: envía el pulso ultrasónico
#define ECHO_PIN 33
#define TRIG_PIN 32

// ======================================================
// CONFIGURACIÓN DE PINES - SERVO MOTOR
// ======================================================
// SERVO_PIN: pin de señal del servo
// SERVO_CERRADO / ABIERTO: ángulos definidos para control
#define SERVO_PIN 23
#define SERVO_CERRADO 0
#define SERVO_ABIERTO 90

// ======================================================
// CONFIGURACIÓN DE PINES - MÓDULO RS485
// ======================================================
// RX: recibe datos desde módulo RS485
// TX: envía datos al módulo RS485
// DIR: controla modo transmisión/recepción
#define RS485_RX_PIN 18
#define RS485_DIR_PIN 17
#define RS485_TX_PIN 16

// UART2 del ESP32 para comunicación RS485
HardwareSerial RS485Serial(2);

// Objeto servo
Servo servoAlimentador;

// Estado actual del servo
bool servoAbierto = false;

// Variables para controlar tiempos sin usar delay()
unsigned long ultimoEnvioDistancia = 0;
unsigned long ultimoEnvioTemperatura = 0;

// ======================================================
// RS485 MODO RECEPCIÓN
// ======================================================
// LOW = escuchar datos
void rs485Recibir()
{
    digitalWrite(RS485_DIR_PIN, LOW);
}

// ======================================================
// RS485 MODO TRANSMISIÓN
// ======================================================
// HIGH = enviar datos
void rs485Transmitir()
{
    digitalWrite(RS485_DIR_PIN, HIGH);
}

// ======================================================
// ENVÍO DE MENSAJE POR RS485
// ======================================================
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

// ======================================================
// ENVÍO DE MENSAJE IDENTIFICADO
// ======================================================
// Agrega DEVICE_ID al inicio de cada mensaje enviado por RS485
void enviarMensajeDispositivo(String mensaje)
{
    String mensajeFinal = "DEVICE:";
    mensajeFinal += DEVICE_ID;
    mensajeFinal += ";";
    mensajeFinal += mensaje;

    enviarRS485(mensajeFinal);
}

// ======================================================
// ENVIAR LECTURA DE SENSOR
// ======================================================
// Envía cualquier lectura usando el mismo formato estructurado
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

// ======================================================
// OBTENER VALOR DE UNA CLAVE EN MENSAJE ESTRUCTURADO
// ======================================================
// Ejemplo de mensaje:
// TARGET:esp32_feeder_01;ORDEN:ABRIR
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

// ======================================================
// VERIFICAR SI LA ORDEN ES PARA ESTE ESP32
// ======================================================
// Acepta:
// TARGET:esp32_feeder_01
// TARGET:TODOS
// TARGET:ALL
// TARGET:esp32_feeder_01,esp32_feeder_02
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

// ======================================================
// ABRIR SERVO
// ======================================================
void abrirServo()
{
    servoAlimentador.write(SERVO_ABIERTO);
    servoAbierto = true;

    Serial.println("SERVO ABIERTO");

    // Reporta evento al backend
    enviarMensajeDispositivo("EVENTO:servo;ESTADO:abierto");
}

// ======================================================
// CERRAR SERVO
// ======================================================
void cerrarServo()
{
    servoAlimentador.write(SERVO_CERRADO);
    servoAbierto = false;

    Serial.println("SERVO CERRADO");

    // Reporta evento al backend
    enviarMensajeDispositivo("EVENTO:servo;ESTADO:cerrado");
}

// ======================================================
// MEDIR DISTANCIA CON HC-SR04
// ======================================================
// Retorna:
// - Distancia en cm
// - -1 si no hubo respuesta
float medirDistancia()
{
    // Limpiar pin trigger
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(5);

    // Pulso de 10 microsegundos
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Esperar pulso de retorno (timeout 30 ms)
    long duration = pulseIn(ECHO_PIN, HIGH, 30000);

    if (duration == 0)
    {
        return -1;
    }

    // Conversión a centímetros
    return duration * 0.0343 / 2;
}

// ======================================================
// ENVIAR LECTURA DE DISTANCIA
// ======================================================
void enviarLecturaDistancia()
{
    float distance = medirDistancia();

    if (distance < 0)
    {
        Serial.println("Sin respuesta del sensor");

        enviarMensajeDispositivo("SENSOR:hc_sr04_1;VARIABLE:distancia;ERROR:sin_respuesta");
    }
    else
    {
        Serial.print("Distancia: ");
        Serial.print(distance);
        Serial.println(" cm");

        enviarLecturaSensor("hc_sr04_1", "distancia", distance, "cm");
    }
}

// ======================================================
// ENVIAR LECTURA DE TEMPERATURA
// ======================================================
// Esta función queda preparada para cuando agregues el sensor DHT22
void enviarLecturaTemperatura()
{
    // Pendiente: aquí se leerá la temperatura real del DHT22
    // Por ahora no se envía nada para evitar datos falsos

    // Ejemplo futuro:
    // enviarLecturaSensor("dht22_1", "temperatura", temperatura, "C");
    // enviarLecturaSensor("dht22_1", "humedad", humedad, "%");
}

// ======================================================
// PROCESAMIENTO DE ÓRDENES SIMPLES
// ======================================================
// Procesa únicamente la orden final: ABRIR, CERRAR, STATUS, etc.
void ejecutarOrden(String orden)
{
    orden.trim();
    orden.toUpperCase();

    // Abrir servo
    if (orden == "ABRIR" || orden == "OPEN" || orden == "ON" || orden == "TRUE" || orden == "1")
    {
        abrirServo();
    }

    // Cerrar servo
    else if (orden == "CERRAR" || orden == "CLOSE" || orden == "OFF" || orden == "FALSE" || orden == "0")
    {
        cerrarServo();
    }

    // Consultar estado actual
    else if (orden == "STATUS" || orden == "ESTADO")
    {
        if (servoAbierto)
        {
            enviarMensajeDispositivo("STATUS:servo;ESTADO:abierto");
        }
        else
        {
            enviarMensajeDispositivo("STATUS:servo;ESTADO:cerrado");
        }
    }

    // Comando desconocido
    else
    {
        Serial.print("Orden desconocida: ");
        Serial.println(orden);

        enviarMensajeDispositivo("ERROR:orden_desconocida");
    }
}

// ======================================================
// PROCESAMIENTO DE ÓRDENES RECIBIDAS
// ======================================================
// Acepta:
// ABRIR
// TARGET:esp32_feeder_01;ORDEN:ABRIR
// TARGET:TODOS;ORDEN:CERRAR
// TARGET:esp32_feeder_01,esp32_feeder_02;ORDEN:STATUS
void procesarOrden(String mensaje)
{
    mensaje.trim();

    // Si el mensaje no tiene TARGET, se procesa como orden simple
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

// ======================================================
// SETUP
// ======================================================
void setup()
{
    // Comunicación serial USB (debug)
    Serial.begin(115200);

    Serial.println("Iniciando sistema...");
    Serial.print("Device ID: ");
    Serial.println(DEVICE_ID);
    Serial.print("Firmware version: ");
    Serial.println(FIRMWARE_VERSION);

    // Configuración sensor
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);

    // Configuración servo
    servoAlimentador.setPeriodHertz(50);
    servoAlimentador.attach(SERVO_PIN, 500, 2400);

    // Estado inicial del servo
    cerrarServo();

    // Configuración RS485
    pinMode(RS485_DIR_PIN, OUTPUT);
    rs485Recibir();

    // Inicializar UART2
    RS485Serial.begin(9600, SERIAL_8N1, RS485_RX_PIN, RS485_TX_PIN);

    delay(2000);

    // Notificar arranque al backend
    String inicio = "EVENTO:esp32;ESTADO:iniciado;VERSION:";
    inicio += FIRMWARE_VERSION;
    enviarMensajeDispositivo(inicio);
}

// ======================================================
// LOOP PRINCIPAL
// ======================================================
void loop()
{
    unsigned long tiempoActual = millis();

    // --------------------------------------------------
    // 1. Medir sensor de distancia según su intervalo
    // --------------------------------------------------
    if (tiempoActual - ultimoEnvioDistancia >= INTERVALO_DISTANCIA_MS)
    {
        ultimoEnvioDistancia = tiempoActual;
        enviarLecturaDistancia();
    }

    // --------------------------------------------------
    // 2. Medir temperatura según su intervalo
    // --------------------------------------------------
    if (tiempoActual - ultimoEnvioTemperatura >= INTERVALO_TEMPERATURA_MS)
    {
        ultimoEnvioTemperatura = tiempoActual;
        enviarLecturaTemperatura();
    }

    // --------------------------------------------------
    // 3. Leer comandos desde monitor serial (USB)
    // --------------------------------------------------
    if (Serial.available())
    {
        String orden = Serial.readStringUntil('\n');
        procesarOrden(orden);
    }

    // --------------------------------------------------
    // 4. Leer comandos desde RS485
    // --------------------------------------------------
    if (RS485Serial.available())
    {
        String ordenRS485 = RS485Serial.readStringUntil('\n');

        Serial.print("Orden RS485: ");
        Serial.println(ordenRS485);

        procesarOrden(ordenRS485);
    }

    delay(10);
}