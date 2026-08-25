#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include "soc/rtc_cntl_reg.h"
#include "esp_camera.h"
#include "secrets.h"

// Pines para ESP32-CAM AI Thinker con camara OV2640.
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

WebServer server(80);
bool cameraReady = false;

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="es">
  <head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32-CAM</title>
    <style>
      body { margin: 0; font-family: Arial, sans-serif; background: #101418; color: #f4f7f9; }
      main { max-width: 920px; margin: 0 auto; padding: 24px; }
      h1 { font-size: 28px; margin: 0 0 16px; }
      img { width: 100%; height: auto; background: #000; border: 1px solid #2a323a; }
      .actions { display: flex; gap: 12px; margin: 16px 0; flex-wrap: wrap; }
      a, button { color: #101418; background: #8fd14f; border: 0; padding: 10px 14px; text-decoration: none; font-weight: 700; cursor: pointer; }
    </style>
  </head>
  <body>
    <main>
      <h1>ESP32-CAM</h1>
      <div class="actions">
        <a href="/capture" target="_blank">Foto JPG</a>
        <button onclick="sendAlert()">Enviar Telegram</button>
        <button onclick="refreshImage()">Actualizar</button>
      </div>
      <img id="cam" src="/capture" alt="Camara ESP32-CAM">
    </main>
    <script>
      let refreshTimer = null;

      function refreshImage() {
        document.getElementById('cam').src = '/capture?ts=' + Date.now();
      }

      async function sendAlert() {
        if (refreshTimer) {
          clearInterval(refreshTimer);
          refreshTimer = null;
        }
        const response = await fetch('/alert');
        alert(await response.text());
        refreshImage();
        refreshTimer = setInterval(refreshImage, 1500);
      }

      refreshTimer = setInterval(refreshImage, 1500);
    </script>
  </body>
</html>
)HTML";

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleCapture() {
  if (!cameraReady) {
    server.send(503, "text/plain", "Camara no inicializada");
    return;
  }

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "Error capturando imagen");
    return;
  }

  server.sendHeader("Content-Disposition", "inline; filename=capture.jpg");
  server.send_P(200, "image/jpeg", reinterpret_cast<const char*>(fb->buf), fb->len);
  esp_camera_fb_return(fb);
}

void handleStream() {
  if (!cameraReady) {
    server.send(503, "text/plain", "Camara no inicializada");
    return;
  }

  WiFiClient client = server.client();
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: multipart/x-mixed-replace; boundary=frame");
  client.println("Cache-Control: no-cache");
  client.println("Connection: close");
  client.println();

  while (client.connected()) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Error capturando frame");
      delay(100);
      continue;
    }

    client.printf("--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
    client.write(fb->buf, fb->len);
    client.print("\r\n");
    esp_camera_fb_return(fb);

    delay(40);
    yield();
  }
}

bool telegramConfigured() {
  return strcmp(TELEGRAM_BOT_TOKEN, "PON_AQUI_TU_BOT_TOKEN") != 0 &&
         strcmp(TELEGRAM_CHAT_ID, "PON_AQUI_TU_CHAT_ID") != 0;
}

bool sendTelegramMessage(const String& text) {
  if (!telegramConfigured()) {
    Serial.println("Telegram no configurado: falta BOT_TOKEN o CHAT_ID.");
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15000);

  if (!client.connect("api.telegram.org", 443)) {
    Serial.println("No se pudo conectar con Telegram.");
    return false;
  }

  String body = "chat_id=" + String(TELEGRAM_CHAT_ID) + "&text=" + text;
  body.replace(" ", "%20");
  body.replace(":", "%3A");
  body.replace("/", "%2F");

  client.printf("POST /bot%s/sendMessage HTTP/1.1\r\n", TELEGRAM_BOT_TOKEN);
  client.println("Host: api.telegram.org");
  client.println("Connection: close");
  client.println("Content-Type: application/x-www-form-urlencoded");
  client.printf("Content-Length: %u\r\n\r\n", body.length());
  client.print(body);

  String statusLine = client.readStringUntil('\n');
  Serial.print("Telegram mensaje respuesta: ");
  Serial.println(statusLine);
  bool ok = statusLine.indexOf("200") > 0;
  client.stop();
  return ok;
}

bool sendTelegramPhoto(const char* caption) {
  if (!cameraReady) {
    Serial.println("No se envia Telegram: camara no inicializada.");
    return false;
  }

  if (!telegramConfigured()) {
    Serial.println("Telegram no configurado: falta BOT_TOKEN o CHAT_ID.");
    return false;
  }

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("No se pudo capturar foto para Telegram.");
    return false;
  }

  const char* host = "api.telegram.org";
  const char* boundary = "----ESP32CAMBoundary";
  String head = "--" + String(boundary) + "\r\n";
  head += "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n";
  head += String(TELEGRAM_CHAT_ID) + "\r\n";
  head += "--" + String(boundary) + "\r\n";
  head += "Content-Disposition: form-data; name=\"caption\"\r\n\r\n";
  head += String(caption) + "\r\n";
  head += "--" + String(boundary) + "\r\n";
  head += "Content-Disposition: form-data; name=\"photo\"; filename=\"alerta.jpg\"\r\n";
  head += "Content-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--" + String(boundary) + "--\r\n";
  uint32_t contentLength = head.length() + fb->len + tail.length();

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15000);

  if (!client.connect(host, 443)) {
    Serial.println("No se pudo conectar con Telegram.");
    esp_camera_fb_return(fb);
    return false;
  }

  client.printf("POST /bot%s/sendPhoto HTTP/1.1\r\n", TELEGRAM_BOT_TOKEN);
  client.printf("Host: %s\r\n", host);
  client.println("Connection: close");
  client.printf("Content-Type: multipart/form-data; boundary=%s\r\n", boundary);
  client.printf("Content-Length: %u\r\n\r\n", contentLength);
  client.print(head);
  client.write(fb->buf, fb->len);
  client.print(tail);
  esp_camera_fb_return(fb);

  String statusLine = client.readStringUntil('\n');
  Serial.print("Telegram respuesta: ");
  Serial.println(statusLine);

  bool ok = statusLine.indexOf("200") > 0;
  while (client.connected() || client.available()) {
    if (client.available()) {
      Serial.write(client.read());
    }
  }
  Serial.println();
  client.stop();
  return ok;
}

void handleAlert() {
  bool ok = sendTelegramPhoto("Alerta SmartBell: boton web activado");
  if (ok) {
    server.send(200, "text/plain", "Foto enviada a Telegram");
    return;
  }

  bool textOk = sendTelegramMessage("Alerta SmartBell: boton web activado. No se pudo adjuntar foto.");
  server.send(textOk ? 200 : 500, "text/plain",
              textOk ? "Alerta enviada sin foto" : "No se pudo enviar la alerta");
}

bool setupCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 10000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 14;
  config.fb_count = 1;

  if (psramFound()) {
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.fb_location = CAMERA_FB_IN_DRAM;
  }

  Serial.println("Inicializando camara...");
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Error inicializando camara: 0x%x\n", err);
    return false;
  }

  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor) {
    sensor->set_framesize(sensor, FRAMESIZE_QVGA);
  }

  Serial.println("Camara inicializada.");
  return true;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Conectando a Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Red Wi-Fi: ");
  Serial.println(WIFI_SSID);
  Serial.print("Camara lista en: http://");
  Serial.println(WiFi.localIP());
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200);
  Serial.setDebugOutput(false);
  delay(500);

  Serial.println();
  Serial.println("Iniciando ESP32-CAM...");

  connectWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/capture", HTTP_GET, handleCapture);
  server.on("/stream", HTTP_GET, handleStream);
  server.on("/alert", HTTP_GET, handleAlert);
  server.begin();

  Serial.println("Servidor HTTP iniciado.");
  sendTelegramMessage("SmartBell conectado. IP: http://" + WiFi.localIP().toString());

  cameraReady = setupCamera();
  if (!cameraReady) {
    Serial.println("Servidor activo, pero la camara fallo. Revisa flex/fuente/modelo.");
  }
}

void loop() {
  server.handleClient();
}
