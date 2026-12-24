// =====================================================================
//  camara.h : inicialización de la OV2640 y captura de fotos
// =====================================================================
#pragma once
#include "esp_camera.h"

static bool camaraLista = false;

static framesize_t tamanoPorCalidad(uint8_t calidad) {
  if (!psramFound()) return FRAMESIZE_SVGA;          // sin PSRAM no cabe más
  switch (calidad) {
    case 0:  return FRAMESIZE_VGA;    // 640x480
    case 2:  return FRAMESIZE_UXGA;   // 1600x1200
    default: return FRAMESIZE_XGA;    // 1024x768
  }
}

static const char* nombreCalidad(uint8_t calidad) {
  switch (calidad) {
    case 0:  return "baja (640x480)";
    case 2:  return "alta (1600x1200)";
    default: return "media (1024x768)";
  }
}

static void aplicarAjustesCamara() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return;
  s->set_framesize(s, tamanoPorCalidad(ajustes.calidad));
  s->set_vflip(s, ajustes.girar ? 1 : 0);
  s->set_hmirror(s, ajustes.girar ? 1 : 0);
}

static bool iniciarCamara() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer   = LEDC_TIMER_0;
  c.pin_d0 = Y2_GPIO_NUM;  c.pin_d1 = Y3_GPIO_NUM;
  c.pin_d2 = Y4_GPIO_NUM;  c.pin_d3 = Y5_GPIO_NUM;
  c.pin_d4 = Y6_GPIO_NUM;  c.pin_d5 = Y7_GPIO_NUM;
  c.pin_d6 = Y8_GPIO_NUM;  c.pin_d7 = Y9_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM;   c.pin_pclk = PCLK_GPIO_NUM;
  c.pin_vsync = VSYNC_GPIO_NUM; c.pin_href = HREF_GPIO_NUM;
  c.pin_sccb_sda = SIOD_GPIO_NUM; c.pin_sccb_scl = SIOC_GPIO_NUM;
  c.pin_pwdn = PWDN_GPIO_NUM;   c.pin_reset = RESET_GPIO_NUM;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.grab_mode    = CAMERA_GRAB_LATEST;   // siempre la imagen más reciente

  if (psramFound()) {
    c.frame_size   = FRAMESIZE_UXGA;     // reserva para el tamaño máximo
    c.jpeg_quality = 12;
    c.fb_count     = 2;
    c.fb_location  = CAMERA_FB_IN_PSRAM;
  } else {
    c.frame_size   = FRAMESIZE_SVGA;
    c.jpeg_quality = 14;
    c.fb_count     = 1;
    c.fb_location  = CAMERA_FB_IN_DRAM;
  }

  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) {
    Serial.printf("[CAMARA] ERROR 0x%x al iniciar. Revisa que el cable plano de la camara este bien metido.\n", err);
    return false;
  }
  aplicarAjustesCamara();
  // Deja que el sensor ajuste exposición y balance de blancos.
  for (int i = 0; i < 3; i++) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
    delay(100);
  }
  Serial.printf("[CAMARA] Lista. PSRAM: %s\n", psramFound() ? "si" : "NO (calidad limitada)");
  return true;
}

// Toma una foto nueva (descarta la que ya estaba en memoria).
// Quien la recibe debe devolverla con esp_camera_fb_return().
static camera_fb_t* tomarFoto(bool usarFlash) {
  if (!camaraLista) return nullptr;
  if (usarFlash) {
    digitalWrite(PIN_FLASH, HIGH);
    delay(150);
  }
  camera_fb_t* vieja = esp_camera_fb_get();
  if (vieja) esp_camera_fb_return(vieja);
  camera_fb_t* fb = esp_camera_fb_get();
  if (usarFlash) digitalWrite(PIN_FLASH, LOW);
  if (!fb) Serial.println("[CAMARA] No se pudo tomar la foto");
  return fb;
}
