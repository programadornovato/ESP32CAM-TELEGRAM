# 📷🚨 Cámara de seguridad con ESP32-CAM que te manda FOTO a Telegram

**Detecta movimiento y te llega la foto al celular en segundos. Cuesta unos $8 USD, no tiene mensualidad y no hay que programar.**

Proyecto del canal de YouTube **Programador Novato**. Una **ESP32-CAM AI-Thinker** con un **sensor de movimiento PIR**: cuando alguien pasa, toma una foto y tu **bot de Telegram** te la manda. También le puedes pedir una foto cuando quieras escribiéndole `/foto`.

| | |
|---|---|
| 🎬 **Presentación de las conexiones** (Enter = siguiente paso) | [`PRESENTACION_ESP32CAM_TELEGRAM.html`](PRESENTACION_ESP32CAM_TELEGRAM.html) |
| 🔌 **Diagrama completo** | [`diagrama.png`](diagrama.png) |
| 💾 **Firmware listo para grabar** | [`firmware/firmware.bin`](firmware/firmware.bin) → dirección **0x0** |

![Diagrama de conexiones](diagrama.png)

## ✨ Qué hace

- 🚨 **Foto al detectar movimiento**, con la fecha y la hora, directo a tu Telegram.
- 📸 **`/foto`**: te manda una foto en el momento, estés donde estés.
- ⏸️ **`/activar` y `/desactivar`**: enciendes o apagas la alarma desde el celular.
- 💡 **Flash opcional** (`/flash`) para fotos de noche.
- 🔒 **Privada**: solo responde a tu cuenta de Telegram. Si alguien más le escribe al bot, lo ignora.
- 🏠 **Ver en tu red**: abre `http://camara.local` (o la IP que te manda el bot) y ves una foto sin pasar por internet.
- 🛠️ **Sin programar**: grabas un solo archivo desde el navegador y configuras todo desde el celular.
- 💸 **Sin mensualidad**: Ring o Blink cobran entre $3 y $10 USD al mes por las alertas con foto. Esta cuesta $0 al mes.

> **Para ser claros sobre la privacidad:** la foto viaja de la cámara a Telegram y de ahí a tu celular (por conexión cifrada). No hay ninguna nube de un fabricante de cámaras ni una app china en medio, pero sí pasa por los servidores de Telegram.

## 🧰 Materiales (≈ $8–9 USD)

| Cantidad | Componente | Nota |
|---|---|---|
| 1 | **ESP32-CAM AI-Thinker** con cámara OV2640 | La más común. Trae 4 MB de PSRAM |
| 1 | **Base ESP32-CAM-MB** (USB) | Normalmente viene con la cámara. Sirve para grabar el firmware |
| 1 | **Sensor PIR HC-SR501** | También sirve el mini **AM312** (mismas conexiones) |
| 1 | Módulo USB-C hembra a pines (o un cable USB recortado) | Para alimentar el montaje final |
| 1 | Cargador de celular de **5 V y al menos 2 A** | Con menos, la cámara se reinicia al usar el Wi-Fi |
| 5 | Cables dupont hembra-hembra | |

## 🔌 Conexiones

| Desde | Hacia |
|---|---|
| PIR **VCC** | ESP32-CAM **5V** |
| PIR **OUT** | ESP32-CAM **IO13** |
| PIR **GND** | ESP32-CAM **GND** |
| Fuente **5V (VBUS)** | ESP32-CAM **5V** |
| Fuente **GND** | ESP32-CAM **GND** |

- El **OUT del HC-SR501 sale a 3.3 V**, así que va directo a IO13 sin resistencias.
- En el HC-SR501, los nombres de los pines están **debajo de la cúpula blanca** (se quita jalándola). No confíes en el orden: lee las letras.
- Ajusta los potenciómetros del PIR: **TIEMPO al mínimo** (todo a la izquierda) y **SENS a la mitad**. El jumper puede quedar en cualquier posición.
- **¿Por qué una fuente aparte y no la base USB?** La base ESP32-CAM-MB tapa todos los pines. Úsala para grabar el firmware y para probar `/foto`. Para el montaje con el sensor, quita la cámara de la base y aliméntala por el pin 5V.

## 💾 Grabar el firmware (sin programar)

1. Pon la ESP32-CAM en su base **ESP32-CAM-MB** y conéctala a la PC con un cable USB **de datos**.
2. Abre **https://esptool.spacehuhn.com/** en Chrome o Edge.
3. **Connect** → elige el puerto (CH340 / USB-SERIAL).
   - Si no conecta: mantén presionado **IO0** en la base, presiona y suelta **RST**, y suelta **IO0**. Vuelve a dar Connect.
4. Dale a **Erase** y espera a que termine.
5. En la dirección escribe **`0x0`**, elige **`firmware/firmware.bin`** y dale a **Program**. Tarda alrededor de un minuto (el archivo pesa 4 MB).
6. Al terminar, dale a **Disconnect** y presiona **RST** en la cámara.

## 🤖 Crear tu bot de Telegram (2 minutos)

1. En Telegram busca **@BotFather** (con la palomita azul) y escríbele **`/newbot`**.
2. Te pide un **nombre** (ejemplo: *Cámara de mi casa*) y un **usuario** que termine en `bot` (ejemplo: *camara_juan_bot*).
3. Te responde con el **token**, algo como `7712345678:AAH3x...`. Cópialo: es la llave de tu bot, **no lo compartas**.

## 📱 Configurar la cámara desde el celular

1. Al encenderse por primera vez, la cámara crea una red Wi-Fi llamada **`Camara-XXXX`** (el LED rojo de atrás parpadea rápido).
2. Conéctate a esa red con el celular. Si no se abre sola la página, entra a **http://192.168.4.1**.
3. Elige tu **Wi-Fi de casa** (tiene que ser de **2.4 GHz**), escribe la contraseña, pega el **token** del bot y elige tu **zona horaria**.
4. El **chat ID** lo puedes dejar vacío. Dale a **Guardar y reiniciar**.
5. Abre tu bot en Telegram y mándale **`/start`**. Te responde *"Listo, esta cámara ahora es tuya"*. Desde ese momento solo te obedece a ti.
6. Espera 30 segundos a que el sensor se estabilice y pásale la mano por enfrente. 🚨📸

**¿Cambiaste de Wi-Fi o quieres otro bot?** Presiona **RST 3 veces seguidas** (una cada segundo) y vuelve a aparecer la red `Camara-XXXX`. También puedes mandarle al bot `/borrar_config SI`.

## 💬 Comandos del bot

| Comando | Qué hace |
|---|---|
| `/foto` | Toma una foto ahora |
| `/activar` / `/desactivar` | Enciende o apaga las alertas de movimiento |
| `/flash` (o `/flash on`, `/flash off`) | Usa o no el LED blanco al tomar la foto |
| `/girar` | Rota la imagen 180° (si pusiste la cámara al revés) |
| `/calidad baja` · `media` · `alta` | 640×480 · 1024×768 · 1600×1200 |
| `/espera 30` | Segundos mínimos entre una alerta y otra (5 a 600) |
| `/estado` | Wi-Fi, señal, IP, memoria, alertas enviadas |
| `/reiniciar` | Reinicia la cámara |
| `/borrar_config SI` | Borra el Wi-Fi y el bot, y vuelve al modo configuración |

Todos los ajustes se guardan y sobreviven a cortes de luz.

## 🩺 Problemas comunes

| Síntoma | Solución |
|---|---|
| Se reinicia sola o dice `Brownout detector was triggered` | Cargador más fuerte (5 V, 2 A) y cable corto. No la alimentes desde el pin 3V3 |
| `Camera init failed` / *"la cámara no respondió"* | El cable plano de la cámara está flojo: levanta la pestaña negra, mételo bien y ciérrala |
| No aparece la red `Camara-XXXX` | Presiona RST 3 veces seguidas |
| No se conecta a mi Wi-Fi | Revisa la contraseña y que la red sea de **2.4 GHz** (no 5 GHz) |
| El bot no contesta | Revisa el token. En el monitor serie aparece *"Token incorrecto"* |
| Manda fotos sin que haya nadie | Baja **SENS** en el PIR, aléjalo de ventanas, sol directo y ventiladores de aire caliente. Sube `/espera` |
| Fotos muy oscuras de noche | `/flash on` (ilumina unos 2–3 m) |
| Fotos de cabeza | `/girar` |

**Ver qué está pasando:** con la cámara en su base USB, abre el **Monitor Serie** del Arduino IDE a **115200** (o `monitor.bat`). Ahí ves cada paso en español.

## 🧑‍💻 Para los que sí quieren programar

- Código fuente en [`fuente/ESP32CAM_TELEGRAM/`](fuente/ESP32CAM_TELEGRAM/). Se abre con el **Arduino IDE 2**.
- Core **esp32 de Espressif 3.3.x**. Placa **"AI Thinker ESP32-CAM"**, Partition Scheme **"Huge APP (3MB No OTA/1MB SPIFFS)"**.
- **No necesita librerías extra**: solo usa lo que trae el core (WiFi, HTTPClient, WebServer, DNSServer, Preferences, esp_camera).
- `compilar.bat` compila con el `arduino-cli` del IDE en una carpeta aparte (`C:\xz\esp32cam`) y deja `firmware/firmware.bin`, que es el bin combinado listo para grabar en 0x0.

| Archivo | Qué contiene |
|---|---|
| `ESP32CAM_TELEGRAM.ino` | Arranque, sensor PIR, comandos del bot |
| `config.h` | Pines y tiempos |
| `ajustes.h` | Configuración guardada en flash (NVS) |
| `camara.h` | Cámara OV2640 y toma de fotos |
| `telegram.h` | Envío de mensajes y fotos, lectura de comandos (sin librerías) |
| `portal.h` | Portal de configuración `Camara-XXXX` y página local |

**Pines usados:** PIR en GPIO13 · flash en GPIO4 · LED rojo en GPIO33. La microSD no se usa, por eso GPIO13 queda libre.
