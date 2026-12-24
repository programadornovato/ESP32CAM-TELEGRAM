// =====================================================================
//  ESP32-CAM + sensor de movimiento PIR -> foto a Telegram
//  config.h : pines y valores por defecto
// =====================================================================
#pragma once

#define VERSION_FIRMWARE "1.0.0"

// ---------- Sensor de movimiento (PIR HC-SR501 / AM312) ----------
// GPIO13 está libre en la ESP32-CAM AI-Thinker porque no usamos la microSD.
#define PIN_PIR        13

// ---------- LEDs de la placa ----------
#define PIN_FLASH      4    // LED blanco grande (flash). Activo en HIGH.
#define PIN_LED_ROJO   33   // LED rojo pequeño de la parte trasera. Activo en LOW.

// ---------- Tiempos ----------
#define CALENTAMIENTO_PIR_S   30   // el PIR da falsas alarmas el primer medio minuto
#define ESPERA_POR_DEFECTO_S  30   // segundos mínimos entre dos alertas
#define SONDEO_TELEGRAM_MS    1500 // cada cuánto se revisan mensajes nuevos
#define WIFI_TIMEOUT_MS       30000
#define PORTAL_TIMEOUT_MS     (5UL * 60UL * 1000UL) // solo si ya había configuración
#define REINICIOS_PARA_PORTAL 3    // presionar RST 3 veces seguidas abre el portal

// ---------- Cámara ESP32-CAM AI-Thinker ----------
#define PWDN_GPIO_NUM   32
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM   26
#define SIOC_GPIO_NUM   27
#define Y9_GPIO_NUM     35
#define Y8_GPIO_NUM     34
#define Y7_GPIO_NUM     39
#define Y6_GPIO_NUM     36
#define Y5_GPIO_NUM     21
#define Y4_GPIO_NUM     19
#define Y3_GPIO_NUM     18
#define Y2_GPIO_NUM      5
#define VSYNC_GPIO_NUM  25
#define HREF_GPIO_NUM   23
#define PCLK_GPIO_NUM   22
