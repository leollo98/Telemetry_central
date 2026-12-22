#pragma once

#define MAX_ITER 50

// Descomente/remova o comentário para testar sem os sensores físicos.
// #define SIMULATED_MODE
#define SIMULATED_UPDATE_INTERVAL_MS 200

// Faixa estimada de energia utilizável do supercapacitor no barramento BAT.
// Ajuste conforme o CI de carga/descarga e a configuração desta revisão.
#define SUPERCAP_MIN_VOLTAGE 3.0f
#define SUPERCAP_MAX_VOLTAGE 4.2f

// Descomente para reativar os logs de coordenadas do toque na Serial.
// #define LOGS

// Pinos UART padrão da ESP32-S3 DevKitC-1 (RX=GPIO44, TX=GPIO43).
#define MHZ19_RX_PIN 44
#define MHZ19_TX_PIN 43

#define SENSOR_I2C_SDA 18
#define SENSOR_I2C_SCL 17
