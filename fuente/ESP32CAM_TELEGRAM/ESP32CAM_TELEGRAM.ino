// =====================================================================
//  Cámara de seguridad con ESP32-CAM: detecta movimiento y te manda
//  la FOTO a Telegram. Sin mensualidad y sin programar.
//
//  Placa:   ESP32-CAM AI-Thinker (OV2640, 4 MB PSRAM)
//  Sensor:  PIR HC-SR501 (o AM312)  OUT -> GPIO13
//  Arduino: core esp32 3.3.x · Placa "AI Thinker ESP32-CAM"
//           Partition Scheme: "Huge APP (3MB No OTA/1MB SPIFFS)"
//
//  Primera vez: la cámara crea la red Wi-Fi "Camara-XXXX".
//  Conéctate con el celular, abre http://192.168.4.1 y escribe tu Wi-Fi
//  y el token de tu bot de Telegram. Para volver a configurar: presiona
//  RST 3 veces seguidas (o manda /borrar_config SI al bot).
// =====================================================================
#include <WiFi.h>
#include <ESPmDNS.h>
#include "time.h"
#include "config.h"
#include "ajustes.h"
#include "camara.h"
#include "telegram.h"
#include "portal.h"

static volatile bool pirDisparo = false;
static unsigned long arranque = 0;
static unsigned long ultimaAlerta = 0;
static unsigned long ultimoSondeo = 0;
static unsigned long wifiPerdidoDesde = 0;
static bool reinicioRapidoLimpio = false;
static bool avisoCalentamiento = false;
static uint32_t alertasEnviadas = 0;

void IRAM_ATTR alDetectarMovimiento() { pirDisparo = true; }

// ---------------------------------------------------------------------
static String fechaHora() {
  struct tm t;
  if (!getLocalTime(&t, 50)) return "";
  char b[32];
  strftime(b, sizeof(b), "%d/%m/%Y %H:%M:%S", &t);
  return b;
}

static String tiempoEncendido() {
  unsigned long s = millis() / 1000;
  char b[32];
  snprintf(b, sizeof(b), "%lud %02lu:%02lu:%02lu", s / 86400, (s / 3600) % 24, (s / 60) % 60, s % 60);
  return b;
}

static void enviarFotoA(const String& chat, const String& pie) {
  camera_fb_t* fb = tomarFoto(ajustes.flash);
  if (!fb) { enviarMensaje(chat, "❌ No se pudo tomar la foto. Revisa la cámara."); return; }
  enviarFoto(chat, fb->buf, fb->len, pie);
  esp_camera_fb_return(fb);
}

static String textoAyuda() {
  return String("📷 Cámara de seguridad\n\n") +
    "/foto - tomar una foto ahora\n"
    "/activar - avisar cuando haya movimiento\n"
    "/desactivar - dejar de avisar\n"
    "/flash - prender o apagar el flash\n"
    "/girar - rotar la imagen 180°\n"
    "/calidad baja | media | alta\n"
    "/espera 30 - segundos entre alertas\n"
    "/estado - ver cómo está la cámara\n"
    "/reiniciar - reiniciar la cámara\n"
    "/borrar_config SI - borrar Wi-Fi y bot";
}

static String textoEstado() {
  String s = "📊 Estado\n";
  s += String("Alarma: ") + (ajustes.alarma ? "ACTIVADA ✅" : "desactivada ⏸️") + "\n";
  s += String("Flash: ") + (ajustes.flash ? "sí" : "no") + "\n";
  s += String("Imagen girada: ") + (ajustes.girar ? "sí" : "no") + "\n";
  s += String("Calidad: ") + nombreCalidad(ajustes.calidad) + "\n";
  s += "Espera entre alertas: " + String(ajustes.espera) + " s\n";
  s += "Alertas enviadas: " + String(alertasEnviadas) + "\n";
  s += "Wi-Fi: " + WiFi.SSID() + " (" + String(WiFi.RSSI()) + " dBm)\n";
  s += "IP local: http://" + WiFi.localIP().toString() + "\n";
  s += "Encendida: " + tiempoEncendido() + "\n";
  s += "Memoria libre: " + String(ESP.getFreeHeap() / 1024) + " KB";
  if (psramFound()) s += " · PSRAM " + String(ESP.getFreePsram() / 1024) + " KB";
  s += "\nFirmware " VERSION_FIRMWARE;
  return s;
}

// ---------------------------------------------------------------------
static void procesarComando(const MensajeTelegram& m) {
  String txt = m.texto;
  txt.trim();
  Serial.printf("[TELEGRAM] Mensaje de %s (%s): %s\n", m.nombre.c_str(), m.chatId.c_str(), txt.c_str());

  // Sin dueño todavía: el primero que mande /start se queda con la cámara.
  if (ajustes.chatId.isEmpty()) {
    if (txt.startsWith("/start")) {
      ajustes.chatId = m.chatId;
      guardarAjustes();
      Serial.printf("[TELEGRAM] Dueno registrado: %s (chat %s)\n", m.nombre.c_str(), m.chatId.c_str());
      enviarMensaje(m.chatId, "✅ Listo " + m.nombre + ", esta cámara ahora es tuya.\nTe mandaré una foto cada vez que detecte movimiento.\n\n" + textoAyuda());
    } else {
      enviarMensaje(m.chatId, "Manda /start para vincular esta cámara contigo.");
    }
    return;
  }
  if (m.chatId != ajustes.chatId) {
    Serial.printf("[TELEGRAM] Ignorado: el chat %s no es el dueno\n", m.chatId.c_str());
    enviarMensaje(m.chatId, "⛔ Esta cámara es privada.");
    return;
  }

  // Comandos: sin distinguir mayúsculas y quitando el @NombreDelBot.
  String cmd = txt, arg = "";
  int esp = txt.indexOf(' ');
  if (esp > 0) { cmd = txt.substring(0, esp); arg = txt.substring(esp + 1); arg.trim(); }
  int arroba = cmd.indexOf('@');
  if (arroba > 0) cmd = cmd.substring(0, arroba);
  cmd.toLowerCase();
  String argMin = arg; argMin.toLowerCase();

  const String& chat = m.chatId;
  if (cmd == "/start" || cmd == "/ayuda" || cmd == "/help") {
    enviarMensaje(chat, textoAyuda());
  } else if (cmd == "/foto") {
    enviarFotoA(chat, "📸 Foto a pedido\n" + fechaHora());
  } else if (cmd == "/activar") {
    ajustes.alarma = true; guardarAjustes();
    enviarMensaje(chat, "✅ Alarma activada. Te aviso si detecto movimiento.");
  } else if (cmd == "/desactivar") {
    ajustes.alarma = false; guardarAjustes();
    enviarMensaje(chat, "⏸️ Alarma desactivada. Puedes pedir fotos con /foto.");
  } else if (cmd == "/flash") {
    if (argMin == "on" || argMin == "si") ajustes.flash = true;
    else if (argMin == "off" || argMin == "no") ajustes.flash = false;
    else ajustes.flash = !ajustes.flash;
    guardarAjustes();
    enviarMensaje(chat, ajustes.flash ? "💡 Flash ENCENDIDO en cada foto." : "🌑 Flash apagado.");
  } else if (cmd == "/girar") {
    ajustes.girar = !ajustes.girar; guardarAjustes(); aplicarAjustesCamara();
    enviarFotoA(chat, ajustes.girar ? "🔄 Imagen girada 180°" : "🔄 Imagen normal");
  } else if (cmd == "/calidad") {
    if (argMin == "baja") ajustes.calidad = 0;
    else if (argMin == "media") ajustes.calidad = 1;
    else if (argMin == "alta") ajustes.calidad = 2;
    else { enviarMensaje(chat, "Usa: /calidad baja, /calidad media o /calidad alta"); return; }
    guardarAjustes(); aplicarAjustesCamara();
    enviarMensaje(chat, String("🖼️ Calidad: ") + nombreCalidad(ajustes.calidad));
  } else if (cmd == "/espera") {
    long s = arg.toInt();
    if (s < 5 || s > 600) { enviarMensaje(chat, "Usa: /espera 30   (de 5 a 600 segundos)"); return; }
    ajustes.espera = s; guardarAjustes();
    enviarMensaje(chat, "⏱️ Esperaré " + String(s) + " s entre una alerta y otra.");
  } else if (cmd == "/estado") {
    enviarMensaje(chat, textoEstado());
  } else if (cmd == "/reiniciar") {
    enviarMensaje(chat, "🔁 Reiniciando...");
    confirmarMensajes();
    delay(500);
    ESP.restart();
  } else if (cmd == "/borrar_config") {
    if (arg != "SI") { enviarMensaje(chat, "⚠️ Esto borra el Wi-Fi y el bot. Para confirmar manda:\n/borrar_config SI"); return; }
    enviarMensaje(chat, "🧹 Configuración borrada. Conéctate a la red Camara-XXXX para configurarla de nuevo.");
    confirmarMensajes();
    borrarAjustes();
    delay(500);
    ESP.restart();
  } else {
    enviarMensaje(chat, "No conozco ese comando.\n\n" + textoAyuda());
  }
}

// ---------------------------------------------------------------------
static bool conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("camara-telegram");
  WiFi.begin(ajustes.ssid.c_str(), ajustes.clave.c_str());
  Serial.printf("[WIFI] Conectando a %s", ajustes.ssid.c_str());
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) {
    digitalWrite(PIN_LED_ROJO, (millis() / 500) % 2 ? HIGH : LOW);
    Serial.print('.');
    delay(250);
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WIFI] No se pudo conectar. Revisa la contrasena y que la red sea de 2.4 GHz.");
    return false;
  }
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);  // respuesta más rápida del bot
  Serial.printf("[WIFI] Conectado. IP: %s (senal %d dBm)\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_FLASH, OUTPUT);
  digitalWrite(PIN_FLASH, LOW);
  pinMode(PIN_LED_ROJO, OUTPUT);
  digitalWrite(PIN_LED_ROJO, HIGH);   // apagado (activo en LOW)
  pinMode(PIN_PIR, INPUT_PULLDOWN);

  Serial.println();
  Serial.println("==============================================");
  Serial.println("  ESP32-CAM + PIR -> FOTO A TELEGRAM  v" VERSION_FIRMWARE);
  Serial.println("==============================================");

  cargarAjustes();
  int reinicios = contarReinicioRapido();
  bool forzarPortal = false;
  if (reinicios >= REINICIOS_PARA_PORTAL) {
    Serial.println("[INICIO] 3 reinicios seguidos: abriendo el modo configuracion.");
    limpiarReinicioRapido();
    forzarPortal = true;
  }

  camaraLista = iniciarCamara();

  if (!ajustes.configurado() || forzarPortal || !conectarWiFi()) {
    iniciarPortal();
    return;
  }

  configTzTime(ajustes.zona.c_str(), "pool.ntp.org", "time.google.com");
  if (MDNS.begin("camara")) Serial.println("[WIFI] Tambien en http://camara.local");
  iniciarPaginaLocal();
  iniciarTelegram();
  descartarMensajesViejos();

  attachInterrupt(digitalPinToInterrupt(PIN_PIR), alDetectarMovimiento, RISING);
  arranque = millis();
  digitalWrite(PIN_LED_ROJO, HIGH);

  if (ajustes.chatId.isEmpty()) {
    Serial.println();
    Serial.println("**************************************************************");
    Serial.println("*  FALTA VINCULAR TU TELEGRAM");
    Serial.println("*  Abre tu bot en Telegram y mandale  /start");
    Serial.println("**************************************************************");
  } else {
    enviarMensaje(ajustes.chatId, String("✅ Cámara encendida\n") +
      (camaraLista ? "" : "⚠️ La cámara no respondió: revisa el cable plano.\n") +
      "El sensor se estabiliza en " + String(CALENTAMIENTO_PIR_S) + " s.\n"
      "Ver en tu red: http://" + WiFi.localIP().toString() + "\n/ayuda para ver los comandos");
  }
  Serial.printf("[PIR] Estabilizando el sensor %d s...\n", CALENTAMIENTO_PIR_S);
}

void loop() {
  if (!reinicioRapidoLimpio && millis() > 8000) {
    limpiarReinicioRapido();
    reinicioRapidoLimpio = true;
  }

  if (enPortal) { atenderPortal(); return; }

  servidor.handleClient();

  // Wi-Fi caído más de 5 minutos: reiniciar.
  if (WiFi.status() != WL_CONNECTED) {
    if (!wifiPerdidoDesde) { wifiPerdidoDesde = millis(); Serial.println("[WIFI] Conexion perdida, reintentando..."); }
    if (millis() - wifiPerdidoDesde > 5UL * 60UL * 1000UL) ESP.restart();
    digitalWrite(PIN_LED_ROJO, (millis() / 500) % 2 ? HIGH : LOW);
    delay(20);
    return;
  }
  if (wifiPerdidoDesde) { wifiPerdidoDesde = 0; digitalWrite(PIN_LED_ROJO, HIGH); Serial.println("[WIFI] Reconectado"); }

  bool calentando = millis() - arranque < CALENTAMIENTO_PIR_S * 1000UL;
  if (!calentando && !avisoCalentamiento) {
    avisoCalentamiento = true;
    Serial.println("[PIR] Listo. Vigilando...");
  }

  // ---- Movimiento ----
  if (pirDisparo) {
    pirDisparo = false;
    unsigned long ahora = millis();
    if (calentando) {
      // ignorar
    } else if (!ajustes.alarma) {
      Serial.println("[PIR] Movimiento (alarma desactivada)");
    } else if (ultimaAlerta && ahora - ultimaAlerta < ajustes.espera * 1000UL) {
      Serial.println("[PIR] Movimiento (en espera entre alertas)");
    } else if (ajustes.chatId.isEmpty()) {
      Serial.println("[PIR] Movimiento, pero falta mandar /start al bot");
    } else {
      ultimaAlerta = ahora;
      alertasEnviadas++;
      Serial.println("[PIR] ¡MOVIMIENTO! Tomando foto...");
      digitalWrite(PIN_LED_ROJO, LOW);
      enviarFotoA(ajustes.chatId, "🚨 ¡Movimiento detectado!\n" + fechaHora());
      digitalWrite(PIN_LED_ROJO, HIGH);
    }
  }

  // ---- Comandos de Telegram ----
  if (millis() - ultimoSondeo > SONDEO_TELEGRAM_MS) {
    ultimoSondeo = millis();
    MensajeTelegram m;
    if (leerMensaje(m) && m.texto.length()) procesarComando(m);
  }
  delay(10);
}
