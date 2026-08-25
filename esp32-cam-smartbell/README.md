# ESP32-CAM SmartBell

Proyecto PlatformIO para ESP32-CAM AI Thinker con camara OV2640.

Funciones:

- Camara por navegador con IP dinamica.
- Foto JPG en `/capture`.
- Stream MJPEG en `/stream`.
- Envio de foto a Telegram desde `/alert`.
- Mensaje de Telegram al arrancar con la IP asignada por DHCP.

## Red

El firmware usa Wi-Fi configurado en `include/secrets.h`.

La IP es dinamica por DHCP. Cuando el ESP32-CAM se conecta, envia al grupo de Telegram:

```text
SmartBell conectado. IP: http://...
```

## Secretos

Copia la plantilla:

```bash
cp include/secrets.example.h include/secrets.h
```

Edita `include/secrets.h`:

```cpp
const char* WIFI_SSID = "TU_WIFI";
const char* WIFI_PASSWORD = "TU_PASSWORD";

const char* TELEGRAM_BOT_TOKEN = "TU_BOT_TOKEN";
const char* TELEGRAM_CHAT_ID = "TU_CHAT_ID";
```

`include/secrets.h` no se sube a Git.

## Compilar

```bash
cd esp32-cam-smartbell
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
cd esp32-cam-smartbell
workon electronica
pio run -t upload
```

Despues de cargar:

1. Quita el puente `GPIO0` a `GND`.
2. Presiona `RST`.
3. Abre el monitor serie:

```bash
workon electronica
pio device monitor --baud 115200 --rts 0 --dtr 0
```

Tambien puedes usar:

- `/` pagina con imagen actualizada y boton de Telegram
- `/stream` video MJPEG
- `/capture` foto JPG
- `/alert` envia foto por Telegram
