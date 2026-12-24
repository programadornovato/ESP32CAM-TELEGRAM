# ESP32CAM-TELEGRAM 📷🚨 — La cámara de seguridad que te manda FOTO al celular

## 🎥 Video del proyecto

👉 **Muy pronto en el canal de YouTube Programador Novato.**

Cámara de seguridad casera con una **ESP32-CAM AI-Thinker** y un **sensor de movimiento PIR**: alguien pasa, toma la foto y tu **bot de Telegram** te la manda. Cuesta unos **$8 USD**, **no tiene mensualidad** y **no hay que programar**.

- 🚨 **Foto al detectar movimiento**, con fecha y hora, directo a tu Telegram.
- 📸 **Foto cuando quieras**: escribe `/foto` desde donde estés.
- ⏸️ **Enciende o apaga la alarma** desde el celular con `/activar` y `/desactivar`.
- 💡 **Flash opcional** para fotos de noche.
- 🔒 **Privada**: solo te obedece a ti. A los demás les responde *"⛔ Esta cámara es privada"*.
- 🏠 **Foto en tu red local**: abre `http://camara.local` desde tu Wi-Fi.
- 📱 **Se configura desde el celular**, sin instalar nada.
- 🇲🇽 Todo en español.

> **Sobre la privacidad:** la foto viaja cifrada de la cámara a los servidores de Telegram y de ahí a tu celular. No pasa por la nube de ningún fabricante de cámaras.

---

## 🧰 Materiales

| Componente | Notas |
|---|---|
| **ESP32-CAM AI-Thinker** con cámara OV2640 | La más común, con PSRAM |
| Base **ESP32-CAM-MB** (USB) | Para grabar el firmware. Normalmente viene con la cámara |
| Sensor de movimiento **PIR HC-SR501** | También sirve el mini **AM312** (revisa el orden de sus pines) |
| **Fuente de poder de 5 V / 2 A** o más | Para alimentar el montaje final. Con menos corriente, la cámara se reinicia al usar el Wi-Fi |
| 5 × cables dupont hembra-hembra | |

## 🔌 Conexiones

[![Diagrama de conexiones ESP32-CAM + PIR](diagrama.png)](https://programadornovato.github.io/ESP32CAM-TELEGRAM/PRESENTACION_ESP32CAM_TELEGRAM.html?completo)

👉 **[Abrir el diagrama completo](https://programadornovato.github.io/ESP32CAM-TELEGRAM/PRESENTACION_ESP32CAM_TELEGRAM.html?completo)** en tu navegador.

🎬 **[Ver presentación animada](https://programadornovato.github.io/ESP32CAM-TELEGRAM/PRESENTACION_ESP32CAM_TELEGRAM.html)**: las conexiones paso a paso (ESP32-CAM → fuente → sensor PIR → celular). Presiona **ENTER** o da clic para avanzar, **←** para regresar, **rueda** para zoom, **F** pantalla completa. También puedes descargar [`PRESENTACION_ESP32CAM_TELEGRAM.html`](PRESENTACION_ESP32CAM_TELEGRAM.html) y abrirla sin internet.

| Componente | Pin | ESP32-CAM |
|---|---|---|
| **PIR HC-SR501** | VCC / OUT / GND | 5V / **IO13** / GND |
| **Fuente de poder 5 V** | + / − | 5V / GND (el que está junto a 5V) |

- Si tu fuente es ajustable, **ponla en 5 V antes de conectar** la cámara. Cuida que **+** y **−** no queden al revés.
- El **OUT del HC-SR501 sale a 3.3 V**: va directo a IO13, sin resistencias.
- Los nombres de los pines del PIR están **debajo de la cúpula blanca** (se quita jalándola). Lee las letras, no confíes en el orden.
- Ajusta los potenciómetros del PIR: **TIEMPO al mínimo** y **SENS a la mitad**.

> ⚠️ La base ESP32-CAM-MB **tapa todos los pines**. Úsala para grabar el firmware y probar `/foto`; para el montaje con el sensor, quita la cámara de la base y aliméntala por el pin **5V**.

## ⚡ Grabar el firmware (sin instalar nada)

1. Pon la ESP32-CAM en su base y conéctala a la PC con un cable USB **de datos**.
2. Abre **https://esptool.spacehuhn.com** (Chrome o Edge) y pulsa **Connect**.
3. Pulsa **Erase** y espera a que termine.
4. Dirección **`0x0`**, elige el `.bin` y pulsa **Program**.
5. Al terminar, pulsa **Disconnect** y presiona **RST** en la cámara.

Archivo a grabar: **[`firmware/firmware.bin`](firmware/firmware.bin)** (ábrelo y pulsa el botón de descargar).

> Si no conecta: mantén presionado **IO0**, presiona y suelta **RST**, suelta **IO0** y vuelve a pulsar **Connect**.

## 🤖 Crear tu bot de Telegram

1. En Telegram busca **@BotFather** (con la palomita azul) y mándale **`/newbot`**.
2. Escribe un **nombre** (*Cámara de mi casa*) y un **usuario** que termine en `bot` (*camara_juan_bot*).
3. Copia el **token** que te responde, algo como `7712345678:AAH3x...`.

> ⚠️ El token es la llave de tu bot: **no lo compartas** ni lo enseñes en capturas.

## 📱 Configurar la cámara desde el celular

1. Conéctate a la red **`Camara-XXXX`**. Si la página no se abre sola, entra a **http://192.168.4.1**.
2. Elige tu Wi-Fi de casa (**2.4 GHz**), escribe la contraseña, pega el **token** y elige tu zona horaria.
3. Deja vacío el **chat ID** y pulsa **Guardar y reiniciar**.
4. Abre tu bot y mándale **`/start`** enseguida: el primero que lo haga queda como dueño de la cámara.
5. Espera 30 segundos a que el sensor se estabilice y pasa enfrente. 🚨📸

> ¿Cambiaste de Wi-Fi o de bot? Presiona **RST 3 veces seguidas** (una por segundo) y vuelve a aparecer la red `Camara-XXXX`.

## 💬 Comandos del bot

| Comando | Qué hace |
|---|---|
| `/foto` | Toma una foto ahora |
| `/activar` · `/desactivar` | Enciende o apaga las alertas de movimiento |
| `/flash` | Enciende o apaga el flash en las fotos (también `/flash on` y `/flash off`) |
| `/girar` | Rota la imagen 180° |
| `/calidad baja` · `media` · `alta` | 640×480 · 1024×768 · 1600×1200 |
| `/espera 30` | Segundos mínimos entre alertas (5 a 600) |
| `/estado` | Wi-Fi, señal, IP, memoria y alertas enviadas |
| `/reiniciar` | Reinicia la cámara |
| `/borrar_config SI` | Borra el Wi-Fi y el bot, y vuelve al modo configuración |
| `/ayuda` | Muestra la lista de comandos |

Los ajustes se guardan aunque se vaya la luz.

## 🩺 Problemas comunes

| Síntoma | Solución |
|---|---|
| Se reinicia sola o sale `Brownout detector was triggered` | Usa una fuente de 5 V / 2 A y cables cortos. No la alimentes por 3V3 |
| `Camera init failed` o *"La cámara no respondió"* | Cable plano flojo: levanta la pestaña negra, mételo bien y ciérrala |
| No aparece la red `Camara-XXXX` | Presiona **RST** 3 veces seguidas |
| No se conecta al Wi-Fi | Revisa la contraseña y que la red sea de **2.4 GHz** |
| El bot no contesta | Revisa el token |
| Manda fotos sin que haya nadie | Baja **SENS**, aleja el PIR de ventanas, sol y aire caliente, o sube `/espera` |
| Fotos oscuras de noche | `/flash on` |

Para ver cada paso en español, conecta la cámara en su base USB y abre el **Monitor Serie** a **115200** (o `monitor.bat`).

## 🛠️ Código fuente

La carpeta **[`fuente/ESP32CAM_TELEGRAM/`](fuente/ESP32CAM_TELEGRAM/)** es un sketch de Arduino **sin librerías externas**:

| Archivo | Qué hace |
|---|---|
| `ESP32CAM_TELEGRAM.ino` | Arranque, sensor PIR y comandos del bot |
| `config.h` | Pines y tiempos |
| `ajustes.h` | Configuración guardada en la memoria de la placa |
| `camara.h` | Cámara OV2640 y toma de fotos |
| `telegram.h` | Envío de mensajes y fotos, lectura de comandos |
| `portal.h` | Portal de configuración `Camara-XXXX` y página local |

### Compilar

Requiere el **Arduino IDE 2** y el core **esp32 de Espressif 3.3.x**.

- **Desde el IDE:** placa **AI Thinker ESP32-CAM**, Partition Scheme **Huge APP (3MB No OTA/1MB SPIFFS)**.
- **Con un clic (Windows):** `compilar.bat` instala el core en `C:\xz\esp32cam`, sin tocar tu IDE, y genera `firmware/firmware.bin` para grabar en 0x0.

---

Hecho por **Programador Novato** 🧡
