// =====================================================================
//  ajustes.h : configuración guardada en la memoria flash (NVS)
// =====================================================================
#pragma once
#include <Preferences.h>

struct Ajustes {
  String ssid;
  String clave;
  String token;       // token del bot de Telegram (de @BotFather)
  String chatId;      // vacío = el primero que mande /start queda como dueño
  String zona = "CST6";  // zona horaria POSIX (por defecto: centro de México)
  bool   alarma = true;  // enviar foto al detectar movimiento
  bool   flash  = false; // prender el LED blanco al tomar la foto
  bool   girar  = false; // rotar la imagen 180° (cámara montada al revés)
  uint16_t espera = ESPERA_POR_DEFECTO_S;
  uint8_t  calidad = 1;  // 0 = baja (VGA), 1 = media (XGA), 2 = alta (UXGA)

  bool configurado() const { return ssid.length() > 0 && token.length() > 0; }
};

static Ajustes ajustes;
static Preferences prefs;
static const char* NS_AJUSTES = "camtg";

static void cargarAjustes() {
  prefs.begin(NS_AJUSTES, true);
  ajustes.ssid    = prefs.getString("ssid", "");
  ajustes.clave   = prefs.getString("clave", "");
  ajustes.token   = prefs.getString("token", "");
  ajustes.chatId  = prefs.getString("chat", "");
  ajustes.zona    = prefs.getString("zona", "CST6");
  ajustes.alarma  = prefs.getBool("alarma", true);
  ajustes.flash   = prefs.getBool("flash", false);
  ajustes.girar   = prefs.getBool("girar", false);
  ajustes.espera  = prefs.getUShort("espera", ESPERA_POR_DEFECTO_S);
  ajustes.calidad = prefs.getUChar("calidad", 1);
  prefs.end();
}

static void guardarAjustes() {
  prefs.begin(NS_AJUSTES, false);
  prefs.putString("ssid", ajustes.ssid);
  prefs.putString("clave", ajustes.clave);
  prefs.putString("token", ajustes.token);
  prefs.putString("chat", ajustes.chatId);
  prefs.putString("zona", ajustes.zona);
  prefs.putBool("alarma", ajustes.alarma);
  prefs.putBool("flash", ajustes.flash);
  prefs.putBool("girar", ajustes.girar);
  prefs.putUShort("espera", ajustes.espera);
  prefs.putUChar("calidad", ajustes.calidad);
  prefs.end();
}

static void borrarAjustes() {
  prefs.begin(NS_AJUSTES, false);
  prefs.clear();
  prefs.end();
}

// Contador de reinicios rápidos: 3 resets seguidos (antes de 8 s) abren el portal.
static int contarReinicioRapido() {
  prefs.begin("reinicios", false);
  int n = prefs.getInt("n", 0) + 1;
  prefs.putInt("n", n);
  prefs.end();
  return n;
}

static void limpiarReinicioRapido() {
  prefs.begin("reinicios", false);
  prefs.putInt("n", 0);
  prefs.end();
}
