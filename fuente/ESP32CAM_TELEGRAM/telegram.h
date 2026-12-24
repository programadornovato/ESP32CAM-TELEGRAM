// =====================================================================
//  telegram.h : enviar mensajes y fotos, y leer comandos del bot
//  Sin librerías extra: solo HTTPClient + WiFiClientSecure del core ESP32.
// =====================================================================
#pragma once
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

static WiFiClientSecure tgCliente;
static int64_t tgOffset = 0;        // siguiente update_id que queremos recibir
static int     tgUltimoCodigo = 0;  // último código HTTP (para /estado y diagnóstico)

struct MensajeTelegram {
  int64_t updateId = 0;
  String  chatId;
  String  texto;
  String  nombre;
};

// ---------- utilidades JSON mínimas ----------
static String jsonEscapar(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    switch (c) {
      case '"':  o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '\n': o += "\\n";  break;
      case '\r': break;
      case '\t': o += "\\t";  break;
      default:   o += c;
    }
  }
  return o;
}

static void agregarUtf8(String& o, uint32_t cp) {
  if (cp < 0x80) { o += (char)cp; }
  else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3F)); }
  else { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
}

// Devuelve el texto de "clave":"..." a partir de 'desde' (con escapes resueltos).
static String jsonTexto(const String& s, const char* clave, int desde = 0) {
  String patron = String("\"") + clave + "\":\"";
  int i = s.indexOf(patron, desde);
  if (i < 0) return "";
  i += patron.length();
  String o;
  while (i < (int)s.length()) {
    char c = s[i++];
    if (c == '"') break;
    if (c != '\\' || i >= (int)s.length()) { o += c; continue; }
    char e = s[i++];
    switch (e) {
      case 'n': o += '\n'; break;
      case 't': o += '\t'; break;
      case 'u': {
        if (i + 4 > (int)s.length()) break;
        uint32_t cp = strtoul(s.substring(i, i + 4).c_str(), nullptr, 16);
        i += 4;
        // Emojis (pares sustitutos) se descartan: no hacen falta para los comandos.
        if (cp < 0xD800 || cp > 0xDFFF) agregarUtf8(o, cp);
        break;
      }
      default: o += e;  // \" \\ \/
    }
  }
  return o;
}

// Devuelve el número (como texto, puede ser negativo) de "clave":123
static String jsonNumero(const String& s, const char* clave, int desde = 0) {
  String patron = String("\"") + clave + "\":";
  int i = s.indexOf(patron, desde);
  if (i < 0) return "";
  i += patron.length();
  int f = i;
  while (f < (int)s.length() && (isdigit((unsigned char)s[f]) || s[f] == '-')) f++;
  return s.substring(i, f);
}

// ---------- peticiones HTTP ----------
static String urlBot(const String& metodo) {
  return "https://api.telegram.org/bot" + ajustes.token + "/" + metodo;
}

static void explicarError(int codigo, const String& respuesta) {
  if (codigo == 401 || codigo == 404)
    Serial.println("[TELEGRAM] Token incorrecto. Revisa el token que te dio @BotFather.");
  else if (codigo == 400 && respuesta.indexOf("chat not found") >= 0)
    Serial.println("[TELEGRAM] Chat no encontrado: abre tu bot en Telegram y mandale /start.");
  else if (codigo == 403)
    Serial.println("[TELEGRAM] El usuario bloqueo al bot. Desbloquealo y manda /start.");
  else if (codigo < 0)
    Serial.printf("[TELEGRAM] Sin conexion con api.telegram.org (%s)\n", HTTPClient::errorToString(codigo).c_str());
  else
    Serial.printf("[TELEGRAM] Error HTTP %d: %s\n", codigo, respuesta.substring(0, 160).c_str());
}

static int tgPost(const String& metodo, const char* tipo, const uint8_t* cuerpo, size_t largo, String* respuesta) {
  HTTPClient http;
  http.setReuse(true);
  http.setTimeout(20000);
  if (!http.begin(tgCliente, urlBot(metodo))) return -1;
  http.addHeader("Content-Type", tipo);
  int codigo = http.POST((uint8_t*)cuerpo, largo);
  String r = codigo > 0 ? http.getString() : "";
  http.end();
  tgUltimoCodigo = codigo;
  if (codigo != 200) {
    explicarError(codigo, r);
    if (codigo < 0) tgCliente.stop();
  }
  if (respuesta) *respuesta = r;
  return codigo;
}

static bool enviarMensaje(const String& chatId, const String& texto) {
  if (chatId.isEmpty()) return false;
  String cuerpo = "{\"chat_id\":" + chatId + ",\"text\":\"" + jsonEscapar(texto) + "\"}";
  return tgPost("sendMessage", "application/json", (const uint8_t*)cuerpo.c_str(), cuerpo.length(), nullptr) == 200;
}

// Envía la foto como multipart/form-data. Arma todo en un solo búfer (en PSRAM si hay).
static bool enviarFoto(const String& chatId, const uint8_t* jpg, size_t largoJpg, const String& pie) {
  if (chatId.isEmpty() || !jpg) return false;
  const char* limite = "----ESP32CAMlimite7MA4YWxkTrZu0gW";
  String cabeza;
  cabeza  = String("--") + limite + "\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + chatId + "\r\n";
  cabeza += String("--") + limite + "\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\n" + pie + "\r\n";
  cabeza += String("--") + limite + "\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"foto.jpg\"\r\n"
            "Content-Type: image/jpeg\r\n\r\n";
  String cola = String("\r\n--") + limite + "--\r\n";

  size_t total = cabeza.length() + largoJpg + cola.length();
  uint8_t* buf = (uint8_t*)(psramFound() ? ps_malloc(total) : malloc(total));
  if (!buf) {
    Serial.println("[TELEGRAM] Sin memoria para la foto. Baja la calidad con /calidad baja");
    return false;
  }
  memcpy(buf, cabeza.c_str(), cabeza.length());
  memcpy(buf + cabeza.length(), jpg, largoJpg);
  memcpy(buf + cabeza.length() + largoJpg, cola.c_str(), cola.length());

  String tipo = String("multipart/form-data; boundary=") + limite;
  uint32_t t0 = millis();
  int codigo = tgPost("sendPhoto", tipo.c_str(), buf, total, nullptr);
  free(buf);
  if (codigo == 200) Serial.printf("[TELEGRAM] Foto enviada (%u KB en %lu ms)\n", (unsigned)(largoJpg / 1024), (unsigned long)(millis() - t0));
  return codigo == 200;
}

// Pide el siguiente mensaje pendiente (uno a la vez). Devuelve true si hay uno.
static bool leerMensaje(MensajeTelegram& m) {
  HTTPClient http;
  http.setReuse(true);
  http.setTimeout(8000);
  String url = urlBot("getUpdates") + "?limit=1&timeout=0&allowed_updates=%5B%22message%22%5D&offset=" + String((long long)tgOffset);
  if (!http.begin(tgCliente, url)) return false;
  int codigo = http.GET();
  String r = codigo > 0 ? http.getString() : "";
  http.end();
  tgUltimoCodigo = codigo;
  if (codigo != 200) {
    explicarError(codigo, r);
    if (codigo < 0) tgCliente.stop();
    return false;
  }
  String id = jsonNumero(r, "update_id");
  if (id.isEmpty()) return false;
  m.updateId = atoll(id.c_str());
  tgOffset = m.updateId + 1;
  int chat = r.indexOf("\"chat\":{");
  m.chatId = chat >= 0 ? jsonNumero(r, "id", chat) : "";
  m.texto  = jsonTexto(r, "text");
  m.nombre = jsonTexto(r, "first_name");
  return true;
}

// Al arrancar se ignoran los comandos viejos (si no, /reiniciar se repetiría sin fin).
static void descartarMensajesViejos() {
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(tgCliente, urlBot("getUpdates") + "?offset=-1&limit=1&timeout=0")) return;
  int codigo = http.GET();
  String r = codigo > 0 ? http.getString() : "";
  http.end();
  tgUltimoCodigo = codigo;
  if (codigo != 200) { explicarError(codigo, r); return; }
  String id = jsonNumero(r, "update_id");
  if (!id.isEmpty()) tgOffset = atoll(id.c_str()) + 1;
}

// Confirma a Telegram que ya procesamos todo (antes de reiniciar).
static void confirmarMensajes() {
  HTTPClient http;
  http.setTimeout(5000);
  if (!http.begin(tgCliente, urlBot("getUpdates") + "?limit=1&timeout=0&offset=" + String((long long)tgOffset))) return;
  http.GET();
  http.end();
}

static void iniciarTelegram() {
  // Conexión cifrada (TLS) sin verificar el certificado del servidor: así no
  // deja de funcionar cuando Telegram renueva sus certificados.
  tgCliente.setInsecure();
}
