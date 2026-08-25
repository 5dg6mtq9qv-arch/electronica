# ESP32-CAM OV2640 Telegram

Proyecto PlatformIO para ESP32-CAM AI Thinker con camara OV2640.

Funciones:

- Camara por navegador con IP dinamica.
- Foto JPG en `/capture`.
- Stream MJPEG en `/stream`.
- Envio de foto a Telegram desde `/alert`.

## Red

El firmware usa:

- Wi-Fi: configurado en `src/main.cpp`
- IP dinamica por DHCP
- El ESP32-CAM envia la IP al grupo de Telegram al conectarse

Cuando llegue el mensaje, abre la IP recibida:

```text
SmartBell conectado. IP: http://...
```

## Telegram

Edita `src/main.cpp` y configura:

```cpp
const char* TELEGRAM_BOT_TOKEN = "PON_AQUI_TU_BOT_TOKEN";
const char* TELEGRAM_CHAT_ID = "PON_AQUI_TU_CHAT_ID";
```

Sin esos valores el navegador funciona, pero Telegram no enviara fotos.

## Compilar

```bash
export WORKON_HOME=$HOME/.virtualenvs
source /usr/share/virtualenvwrapper/virtualenvwrapper.sh
workon electronica
pio run
```

## Subir al ESP32-CAM

Conecta un adaptador USB-serial:

- `5V` a `5V`
- `GND` a `GND`
- `TX` del adaptador a `U0R` del ESP32-CAM
- `RX` del adaptador a `U0T` del ESP32-CAM
- `GPIO0` a `GND` solo para cargar el firmware

Luego ejecuta:

```bash
workon electronica
pio run -t upload
```

Despues de cargar:

1. Quita el puente `GPIO0` a `GND`.
2. Presiona `RST`.
3. Abre el monitor serie:

```bash
workon electronica
pio device monitor
```

El monitor mostrara una linea como:

```text
Camara lista en: http://192.168.27.188
```

Tambien puedes usar:

- `/` pagina con stream
- `/stream` video MJPEG
- `/capture` foto JPG
- `/alert` envia foto por Telegram
