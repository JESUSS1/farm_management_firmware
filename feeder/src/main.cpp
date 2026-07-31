#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Servo.h>
#include <Preferences.h>
#include "config.h"
#include "wifi_client.h"

WiFiServer server(5002);

String g_deviceKey = "";

//=========================================
// Pines
//=========================================
#define SERVO_PIN 18
#define RELAY_PIN 23 // Canal 1 del módulo de 4 relés

//=========================================
// Servo
//=========================================
Servo servo;

const int POSICION_CERRADO = 0;
const int POSICION_ABIERTO = 90;

const unsigned long TIEMPO_ESTABILIZACION_RELE_MS = 300; // ⏱️ Tiempo para que el relé haga clic y se estabilice
const unsigned long TIEMPO_MOVIMIENTO_SERVO_MS = 3000;   // ⏱️ Tiempo que tarda el servo en moverse

//=========================================
// Comandos
//=========================================
const String CMD_ABRIR = "TURN_ON_FEEDER";
const String CMD_CERRAR = "TURN_OFF_FEEDER";

//=========================================
// Relé
//=========================================
void encenderAlimentacionServo()
{
    digitalWrite(RELAY_PIN, LOW);         // Activo en LOW (para la mayoría de módulos)
    delay(TIEMPO_ESTABILIZACION_RELE_MS); // ⚠️ ESPERAR a que el relé se estabilice
    Serial.println("🔌 Relé ON (estabilizado)");
}

void apagarAlimentacionServo()
{
    digitalWrite(RELAY_PIN, HIGH); // Apagado en HIGH
    Serial.println("🔌 Relé OFF");
}

//=========================================
// Servo
//=========================================
void moverServo(int posicion)
{
    Serial.println("🔄 Moviendo servo...");
    servo.attach(SERVO_PIN);
    servo.write(posicion);
    delay(TIEMPO_MOVIMIENTO_SERVO_MS);
    servo.detach();

    Serial.print("✅ Servo en posición: ");
    Serial.print(posicion);
    Serial.println("°");
}

void abrirCompuerta()
{
    Serial.println("🔓 Abriendo compuerta...");
    encenderAlimentacionServo();  // 1. Relé ON + espera
    moverServo(POSICION_ABIERTO); // 2. Mover servo
    apagarAlimentacionServo();    // 3. Relé OFF
    Serial.println("✅ Compuerta abierta");
}

void cerrarCompuerta()
{
    Serial.println("🔒 Cerrando compuerta...");
    encenderAlimentacionServo();  // 1. Relé ON + espera
    moverServo(POSICION_CERRADO); // 2. Mover servo
    apagarAlimentacionServo();    // 3. Relé OFF
    Serial.println("✅ Compuerta cerrada");
}

//=========================================
// Setup
//=========================================
void setup()
{
    delay(1000);
    Serial.begin(115200);
    Serial.println("\n=================================");
    Serial.println("   🚪 CONTROL DE COMPUERTA");
    Serial.println("=================================");

    // Configurar relé
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, HIGH); // Relé apagado al inicio
    Serial.println("✅ Relé inicializado (apagado)");

    // Conectar WiFi
    conectarWiFi();

    // Leer device_key desde NVS
    Preferences preferences;
    preferences.begin("farm", false);
    g_deviceKey = preferences.getString("device_key", "");
    preferences.end();

    if (g_deviceKey == "")
    {
        String mac = WiFi.macAddress();
        Serial.println("=== REGISTRO ===");
        Serial.print("MAC: ");
        Serial.println(mac);
        g_deviceKey = registrarAlCentral(mac);

        while (g_deviceKey == "")
        {
            Serial.println("=== DISPOSITIVO NO REGISTRADO ===");
            Serial.print("MAC: ");
            Serial.println(mac);
            Serial.println("Agrega esta MAC a la BD y espera a que se registre automaticamente.");
            Serial.println("Reintentando en 60s...");

            delay(60000);
            g_deviceKey = registrarAlCentral(mac);
        }

        preferences.begin("farm", false);
        preferences.putString("device_key", g_deviceKey);
        preferences.end();
        Serial.print("Device Key guardado en NVS: ");
        Serial.println(g_deviceKey);
    }
    else
    {
        Serial.print("Device Key desde NVS: ");
        Serial.println(g_deviceKey);
    }

    // Anunciarse al central siempre para que registre la IP
    String saludo = "CHILD_DEVICE:" + g_deviceKey + ";EVENTO:iniciado;VERSION:";
    saludo += FIRMWARE_VERSION;
    enviarAlCentral(saludo);

    server.begin();
    Serial.println("✅ Servidor TCP iniciado en puerto 5002");
    Serial.println("=================================\n");
    Serial.println("📋 Comandos disponibles:");
    Serial.println("  - abrir   → Abrir compuerta");
    Serial.println("  - cerrar  → Cerrar compuerta");
    Serial.println("  - status  → Ver estado del sistema");
    Serial.println("  (TCP: TURN_ON_FEEDER, TURN_OFF_FEEDER, STATUS)");
    Serial.println();
}

//=========================================
// Loop
//=========================================
void loop()
{
    // ==========================================
    // 1. COMANDOS POR MONITOR SERIAL
    // ==========================================
    if (Serial.available())
    {
        String comando = Serial.readStringUntil('\n');
        comando.trim();

        if (comando == "abrir" || comando == "ABRIR")
        {
            abrirCompuerta();
        }
        else if (comando == "cerrar" || comando == "CERRAR")
        {
            cerrarCompuerta();
        }
        else if (comando == "status" || comando == "STATUS")
        {
            Serial.println("📊 Estado del sistema:");
            Serial.print("   - WiFi: ");
            Serial.println(WiFi.status() == WL_CONNECTED ? "Conectado ✅" : "Desconectado ❌");
            Serial.print("   - IP: ");
            Serial.println(WiFi.localIP());
            Serial.print("   - Relé: ");
            Serial.println(digitalRead(RELAY_PIN) == LOW ? "ON 🔌" : "OFF ⚡");
        }
        else
        {
            Serial.println("❌ Comando no reconocido");
            Serial.println("   Usa: abrir, cerrar, status");
        }
    }

    // ==========================================
    // 2. COMANDOS POR TCP (WiFi)
    // ==========================================
    WiFiClient client = server.available();

    if (client)
    {
        Serial.println("📱 Cliente TCP conectado");

        while (client.connected() || client.available())
        {
            if (client.available())
            {
                String comando = client.readStringUntil('\n');
                comando.trim();

                if (comando == CMD_ABRIR)
                {
                    abrirCompuerta();
                    client.println("✅ OK: Compuerta abierta");
                }
                else if (comando == CMD_CERRAR)
                {
                    cerrarCompuerta();
                    client.println("✅ OK: Compuerta cerrada");
                }
                else if (comando == "STATUS")
                {
                    client.println("✅ ESP32 funcionando");
                    client.print("IP: ");
                    client.println(WiFi.localIP());
                    client.println("Comandos: TURN_ON_FEEDER, TURN_OFF_FEEDER, STATUS");
                }
                else
                {
                    client.println("❌ ERROR: Comando no reconocido");
                    client.println("Comandos: TURN_ON_FEEDER, TURN_OFF_FEEDER, STATUS");
                }
            }
            delay(1);
        }

        client.stop();
        Serial.println("📱 Cliente TCP desconectado");
    }

    delay(1);
}