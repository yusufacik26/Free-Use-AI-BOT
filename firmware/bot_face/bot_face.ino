/*
  AI Mini Bot - Face (OLED SH1106 1.3") + Camera
  XIAO ESP32S3 Sense
  OLED: SDA = D4, SCL = D5
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"
#include <string.h>
#include "control_page.h"

#define ENABLE_CAMERA 1

// ---------- display ----------
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C
#define SSD1306_WHITE SH110X_WHITE
#define SSD1306_BLACK SH110X_BLACK
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------- wifi ----------
const char* ssid     = "Ysf";
const char* password = "12345678";
WebServer server(80);

// ---------- camera pins ----------
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     10
#define SIOD_GPIO_NUM     40
#define SIOC_GPIO_NUM     39
#define Y9_GPIO_NUM       48
#define Y8_GPIO_NUM       11
#define Y7_GPIO_NUM       12
#define Y6_GPIO_NUM       14
#define Y5_GPIO_NUM       16
#define Y4_GPIO_NUM       18
#define Y3_GPIO_NUM       17
#define Y2_GPIO_NUM       15
#define VSYNC_GPIO_NUM    38
#define HREF_GPIO_NUM     47
#define PCLK_GPIO_NUM     13

bool cameraReady = false;
bool oledReady = false;

// ---------- emotion state ----------
enum Emotion { NEUTRAL, HAPPY, SAD, ANGRY, SURPRISED, THINKING, LISTENING, TALKING, SLEEP,
               SEARCHING, LOADING, SCANNING, WIFI, MEMORY, SAVING };
Emotion current = NEUTRAL;

// ---------- timing ----------
unsigned long lastFrame = 0;
const int FRAME_MS = 33;

bool blinking = false;
unsigned long blinkStart = 0;
unsigned long nextBlink = 0;
const int BLINK_MS = 180;

const int CX = 64, CY = 32;
const int EYE_W = 34, EYE_H = 40, EYE_R = 10;
const int EYE_GAP = 20;

// ---------- yuz cizim fonksiyonlari ----------
float blinkOpenness() {
  if (!blinking) return 1.0;
  unsigned long e = millis() - blinkStart;
  if (e >= (unsigned long)BLINK_MS) { blinking = false; return 1.0; }
  float t = (float)e / BLINK_MS;
  return fabs(t - 0.5) * 2.0;
}

void drawOpenEyes(float hScale, int yOffset, int wDelta) {
  int h = (int)(EYE_H * hScale);
  if (h < 4) h = 4;
  int w = EYE_W + wDelta;
  int y  = CY - h / 2 + yOffset;
  int lx = CX - EYE_GAP / 2 - w;
  int rx = CX + EYE_GAP / 2;
  display.fillRoundRect(lx, y, w, h, EYE_R, SSD1306_WHITE);
  display.fillRoundRect(rx, y, w, h, EYE_R, SSD1306_WHITE);
}

void drawHappyEyes() {
  int r = 18, y = CY - 2;
  int lcx = CX - EYE_GAP / 2 - r;
  int rcx = CX + EYE_GAP / 2 + r;
  display.fillCircle(lcx, y, r, SSD1306_WHITE);
  display.fillCircle(rcx, y, r, SSD1306_WHITE);
  display.fillRect(0, y, SCREEN_WIDTH, r + 3, SSD1306_BLACK);
}

void drawSurprisedEyes() {
  int r = 19;
  int lcx = CX - EYE_GAP / 2 - r + 3;
  int rcx = CX + EYE_GAP / 2 + r - 3;
  int y = CY;
  display.fillCircle(lcx, y, r, SSD1306_WHITE);
  display.fillCircle(rcx, y, r, SSD1306_WHITE);
  display.fillCircle(lcx, y, r / 2, SSD1306_BLACK);
  display.fillCircle(rcx, y, r / 2, SSD1306_BLACK);
}

void drawAngryEyes() {
  int h = 40, w = 34, y = CY - h / 2 + 2;
  int lx = CX - EYE_GAP / 2 - w;
  int rx = CX + EYE_GAP / 2;
  display.fillRoundRect(lx, y, w, h, EYE_R, SSD1306_WHITE);
  display.fillRoundRect(rx, y, w, h, EYE_R, SSD1306_WHITE);
  int cw = 26, ch = 20;
  display.fillTriangle(lx + w, y, lx + w - cw, y, lx + w, y + ch, SSD1306_BLACK);
  display.fillTriangle(rx,     y, rx + cw,     y, rx,     y + ch, SSD1306_BLACK);
}

void drawSadEyes() {
  int h = 30, w = 34, y = CY - h / 2 + 6;
  int lx = CX - EYE_GAP / 2 - w;
  int rx = CX + EYE_GAP / 2;
  display.fillRoundRect(lx, y, w, h, EYE_R, SSD1306_WHITE);
  display.fillRoundRect(rx, y, w, h, EYE_R, SSD1306_WHITE);
  int cw = 26, ch = 20;
  display.fillTriangle(lx,     y, lx + cw,     y, lx,     y + ch, SSD1306_BLACK);
  display.fillTriangle(rx + w, y, rx + w - cw, y, rx + w, y + ch, SSD1306_BLACK);
}

void drawThinkingEyes() {
  int h = 26, w = 34, xs = 6, ys = -4;
  int y  = CY - h / 2 + ys;
  int lx = CX - EYE_GAP / 2 - w + xs;
  int rx = CX + EYE_GAP / 2 + xs;
  display.fillRoundRect(lx, y, w, h, EYE_R, SSD1306_WHITE);
  display.fillRoundRect(rx, y, w, h, EYE_R, SSD1306_WHITE);
}

void drawSleepEyes() {
  int w = 34, y = CY;
  int lx = CX - EYE_GAP / 2 - w;
  int rx = CX + EYE_GAP / 2;
  display.fillRoundRect(lx, y - 2, w, 5, 2, SSD1306_WHITE);
  display.fillRoundRect(rx, y - 2, w, 5, 2, SSD1306_WHITE);
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(98, 8);  display.print("z");
  display.setCursor(106, 0); display.print("z");
}

void drawEyesShift(int xs, int ys, float hScale) {
  int h = (int)(EYE_H * hScale);
  if (h < 4) h = 4;
  int w = EYE_W;
  int y  = CY - h / 2 + ys;
  int lx = CX - EYE_GAP / 2 - w + xs;
  int rx = CX + EYE_GAP / 2 + xs;
  display.fillRoundRect(lx, y, w, h, EYE_R, SSD1306_WHITE);
  display.fillRoundRect(rx, y, w, h, EYE_R, SSD1306_WHITE);
}

void drawSearching() {
  int xs = (int)(14 * sin(millis() / 180.0));
  drawEyesShift(xs, 0, 0.8);
}

void drawLoading() {
  int r = 16, dots = 12;
  int head = (int)(millis() / 80) % dots;
  for (int i = 0; i < dots; i++) {
    float a = (2 * PI * i) / dots;
    int x = CX + (int)(r * cos(a));
    int y = CY + (int)(r * sin(a));
    int dist = (i - head + dots) % dots;
    int rad = (dist == 0) ? 3 : (dist == 1 ? 2 : (dist == 2 ? 1 : 0));
    if (rad > 0) display.fillCircle(x, y, rad, SSD1306_WHITE);
  }
}

void drawScanning() {
  drawEyesShift(0, 0, 0.55);
  int x = (int)(CX + 60 * sin(millis() / 300.0));
  display.drawFastVLine(x, 0, SCREEN_HEIGHT, SSD1306_WHITE);
}

void drawWifi() {
  int by = 46;
  display.fillCircle(CX, by, 3, SSD1306_WHITE);
  int phase = (int)(millis() / 300) % 4;
  for (int k = 1; k <= 3; k++) {
    if (k <= phase) {
      int rr = k * 11;
      for (int deg = 225; deg <= 315; deg += 5) {
        float a = deg * PI / 180.0;
        int x = CX + (int)(rr * cos(a));
        int y = by + (int)(rr * sin(a));
        display.drawPixel(x, y, SSD1306_WHITE);
      }
    }
  }
}

void drawMemory() {
  drawEyesShift(-6, -3, 0.8);
  int phase = (int)(millis() / 250) % 3;
  int bx = 98, by = 22;
  for (int i = 0; i < 3; i++) {
    if (i <= phase) display.fillCircle(bx + i * 7, by - i * 7, (i == 2 ? 1 : 2), SSD1306_WHITE);
  }
}

void drawSaving() {
  drawEyesShift(0, -5, 0.7);
  int w = 80, x = (SCREEN_WIDTH - w) / 2, y = 52, h = 7;
  display.drawRoundRect(x, y, w, h, 2, SSD1306_WHITE);
  int fill = (int)(millis() / 18) % (w - 2);
  display.fillRect(x + 1, y + 1, fill, h - 2, SSD1306_WHITE);
}

void renderFace() {
  display.clearDisplay();
  switch (current) {
    case NEUTRAL:   drawOpenEyes(blinkOpenness(), 0, 0); break;
    case LISTENING: { float pulse = 1.0 + 0.06 * sin(millis() / 250.0); drawOpenEyes(blinkOpenness() * pulse, 0, 2); break; }
    case TALKING:   { int bob = (int)(2 * sin(millis() / 90.0)); drawOpenEyes(blinkOpenness(), bob, 0); break; }
    case HAPPY:     drawHappyEyes();     break;
    case SAD:       drawSadEyes();       break;
    case ANGRY:     drawAngryEyes();     break;
    case SURPRISED: drawSurprisedEyes(); break;
    case THINKING:  drawThinkingEyes();  break;
    case SLEEP:     drawSleepEyes();     break;
    case SEARCHING: drawSearching();     break;
    case LOADING:   drawLoading();       break;
    case SCANNING:  drawScanning();      break;
    case WIFI:      drawWifi();          break;
    case MEMORY:    drawMemory();        break;
    case SAVING:    drawSaving();        break;
  }
  display.display();
}

void updateBlink() {
  if (current != NEUTRAL && current != LISTENING && current != TALKING) return;
  unsigned long now = millis();
  if (!blinking && now > nextBlink) {
    blinking = true;
    blinkStart = now;
    nextBlink = now + random(2500, 6000);
  }
}

// ---------- camera ----------
bool initCameraOnce(int xclk_hz) {
  camera_config_t config;
  memset(&config, 0, sizeof(config));

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk  = XCLK_GPIO_NUM;
  config.pin_pclk  = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href  = HREF_GPIO_NUM;
  
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.sccb_i2c_port = 1; // <--- ÇÖKMEYİ ENGELLEYEN EKSİK SATIR BURASI! Kamerayı 2. kanala aldık.
  
  config.pin_pwdn  = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = xclk_hz;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_VGA;
  config.jpeg_quality = 12;
  config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
#if defined(CAMERA_FB_IN_PSRAM)
  config.fb_location  = CAMERA_FB_IN_PSRAM;
#endif

  if (psramFound()) {
    config.fb_count = 2;
  } else {
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera baslatilamadi: 0x%x\n", err);
    return false;
  }
  return true;
}

bool initCamera() {
  delay(300);
  if (!initCameraOnce(20000000)) {
    Serial.println("Kamera taninmadi.");
    return false;
  }
  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    s->set_vflip(s, 1);
    s->set_hmirror(s, 0);
  }
  Serial.println("Kamera hazir.");
  return true;
}

// ---------- web endpoints ----------
void handleCapture() {
  if (!cameraReady) {
    server.send(503, "text/plain", "Kamera hazir degil");
    return;
  }
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "Goruntu alinamadi");
    return;
  }
  server.setContentLength(fb->len);
  server.send(200, "image/jpeg", "");
  WiFiClient client = server.client();
  client.write(fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

Emotion parseEmotion(String s) {
  s.toLowerCase();
  if (s == "neutral")   return NEUTRAL;
  if (s == "happy")     return HAPPY;
  if (s == "sad")       return SAD;
  if (s == "angry")     return ANGRY;
  if (s == "surprised") return SURPRISED;
  if (s == "thinking")  return THINKING;
  if (s == "listening") return LISTENING;
  if (s == "talking")   return TALKING;
  if (s == "sleep")     return SLEEP;
  if (s == "searching") return SEARCHING;
  if (s == "loading")   return LOADING;
  if (s == "scanning")  return SCANNING;
  if (s == "wifi")      return WIFI;
  if (s == "memory")    return MEMORY;
  if (s == "saving")    return SAVING;
  return NEUTRAL;
}

void handleSet() {
  if (!server.hasArg("e")) { server.send(400, "text/plain", "e parametresi eksik"); return; }
  current = parseEmotion(server.arg("e"));
  server.send(200, "text/plain", "ok:" + server.arg("e"));
}

void handleRoot() {
  server.send_P(200, "text/html", CONTROL_PAGE);
}

void setupRoutes() {
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/capture", handleCapture);

  auto reg = [](const char* p, Emotion e) {
    server.on(p, [e]() { current = e; server.send(200, "text/plain", "ok"); });
  };
  reg("/neutral", NEUTRAL);   reg("/happy", HAPPY);       reg("/sad", SAD);
  reg("/angry", ANGRY);       reg("/surprised", SURPRISED); reg("/thinking", THINKING);
  reg("/listening", LISTENING); reg("/talking", TALKING);  reg("/sleep", SLEEP);
  reg("/searching", SEARCHING); reg("/loading", LOADING);  reg("/scanning", SCANNING);
  reg("/wifi", WIFI);         reg("/memory", MEMORY);      reg("/saving", SAVING);
}

void setup() {
  Serial.begin(115200);
  delay(1000); // Sistemin oturmasi icin bekle

  // KARTIN ANA GÜCÜNÜ AÇ (Kamera stabilitesi için)
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);
  delay(500);

  // EKRANI VE I2C HATTINI GUVENCEYE AL
  Wire.begin(5, 6); // D4, D5 yerine pin numarası garantidir
  Wire.setClock(400000); // Hızı geri yükselttik ki sistem kasmasın
  
  // Karıncalanmayı engelleyen false, false taktiği
  if (display.begin(0x3C, false)) { 
    oledReady = true;
    display.clearDisplay();
    display.display();      
    delay(100);
    
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("OLED HAZIR");
    display.println("WiFi Bekleniyor...");
    display.display();
  }

  randomSeed(micros());

  // 2. ADIM: WIFI (15 sn zaman asimi ile)
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("WiFi araniyor");

  int noktaSayisi = 0;
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    delay(500);
    Serial.print(".");

    if (oledReady) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("Baglaniliyor:");
      display.println(ssid);
      display.setCursor(0, 30);
      for (int i = 0; i < noktaSayisi; i++) display.print(".");
      display.display();
      noktaSayisi++;
      if (noktaSayisi > 15) noktaSayisi = 0;
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Baglandi!");
    Serial.print("Bot IP: ");
    Serial.println(WiFi.localIP());

    if (oledReady) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("WiFi Baglandi!");
      display.setCursor(0, 20);
      display.println("IP Adresiniz:");
      display.setTextSize(2);
      display.setCursor(0, 35);
      display.println(WiFi.localIP());
      display.display();
      delay(3000);
      display.setTextSize(1);
    }
  } else {
    Serial.println("\nWiFi baglanamadi (SSID/sifre veya 5 GHz ag?). Yuz yine de calisacak.");
    if (oledReady) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("WiFi YOK");
      display.display();
      delay(1500);
    }
  }

  // 3. ADIM: KAMERA
#if ENABLE_CAMERA
  cameraReady = initCamera();
  if (!cameraReady && oledReady) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Kamera HATA");
    display.display();
    delay(1500);
  }
#endif

  // 4. ADIM: WEB SUNUCUSU
  setupRoutes();
  server.begin();
  nextBlink = millis() + 2000;
}

void loop() {
  // 1. Wi-Fi baglantisi koptuysa otomatik tekrar baglan
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi baglantisi koptu! Yeniden baglaniliyor...");
    WiFi.disconnect();
    WiFi.reconnect();
    
    // Agi hemen bogmamak icin ufak bir bekleme
    delay(1000); 
    return; // O anki donguyu iptal et ve basa don
  }

  // 2. Web sunucusundan gelen istekleri dinle
  server.handleClient();
  
  // 3. Ekrani guncelle
  unsigned long now = millis();
  if (oledReady && now - lastFrame >= (unsigned long)FRAME_MS) {
    lastFrame = now;
    updateBlink();
    renderFace();
  }
}
