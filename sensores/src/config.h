#ifndef CONFIG_H
#define CONFIG_H

//==============================================
// Información del dispositivo
//==============================================
#define DEVICE_ID "esp32_A1_01"
#define FIRMWARE_VERSION "0.1.1"

#define INTERVALO_DISTANCIA_MS 10000
#define INTERVALO_TEMPERATURA_MS 60000

//==============================================
// HC-SR04
//==============================================
#define ECHO_PIN 33
#define TRIG_PIN 32

//==============================================
// Servo
//==============================================
#define SERVO_PIN 23
#define SERVO_CERRADO 0
#define SERVO_ABIERTO 90
//==============================================
// RS485
//==============================================
#define RS485_RX_PIN 18
#define RS485_DIR_PIN 17
#define RS485_TX_PIN 16

#endif