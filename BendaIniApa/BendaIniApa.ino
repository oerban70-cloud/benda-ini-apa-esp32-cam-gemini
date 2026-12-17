/*
 * Video YouTube (Short): https://youtube.com/shorts/QqdBF8TwSl8
 * Video tutorial lengkap: https://www.youtube.com/watch?v=o8pPZ16rCoY
 * Channel: Sagalana — https://www.youtube.com/@sagalana8347
 */
/*
 * Benda Ini Apa? ESP32-CAM + Gemini AI
 * Tekan tombol, kamera memotret, foto dikirim ke Gemini,
 * jawabannya muncul di Serial Monitor.
 *
 * Board: AI Thinker ESP32-CAM (OV2640)
 * Wiring: tombol GPIO13 ke GND (pull-up internal),
 *         catu 5V 2A ke pin 5V, GND bersama.
 * LED flash bawaan GPIO4 jadi indikator proses.
 *
 * Isi WIFI_SSID, WIFI_PASSWORD, dan GEMINI_API_KEY di bawah.
 * Kunci API dibuat di Google AI Studio. JANGAN bagikan kunci ini.
 */
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "esp_camera.h"
#include "mbedtls/base64.h"

// ---------- Konfigurasi pengguna ----------
static const char *WIFI_SSID = "NAMA_WIFI_KAMU";
static const char *WIFI_PASSWORD = "PASSWORD_WIFI_KAMU";
static const char *GEMINI_API_KEY = "KUNCI_API_GEMINI_KAMU";
static const char *GEMINI_MODEL = "gemini-2.5-flash";
static const char *PROMPT =
    "Benda apa ini? Jawab dalam Bahasa Indonesia, maksimal dua kalimat. "
    "Sebutkan nama bendanya dan satu kegunaannya.";

// ---------- Pin AI Thinker ESP32-CAM ----------
static const int PIN_TOMBOL = 13;      // tombol ke GND, pull-up internal
static const int PIN_LED_FLASH = 4;    // LED flash bawaan papan
static const int PWDN_GPIO_NUM = 32;
static const int RESET_GPIO_NUM = -1;
static const int XCLK_GPIO_NUM = 0;
static const int SIOD_GPIO_NUM = 26;
static const int SIOC_GPIO_NUM = 27;
static const int Y9_GPIO_NUM = 35;
static const int Y8_GPIO_NUM = 34;
static const int Y7_GPIO_NUM = 39;
static const int Y6_GPIO_NUM = 36;
static const int Y5_GPIO_NUM = 21;
static const int Y4_GPIO_NUM = 19;
static const int Y3_GPIO_NUM = 18;
static const int Y2_GPIO_NUM = 5;
static const int VSYNC_GPIO_NUM = 25;
static const int HREF_GPIO_NUM = 23;
static const int PCLK_GPIO_NUM = 22;

static const unsigned long DEBOUNCE_MS = 50;
static const unsigned long JEDA_ANTAR_FOTO_MS = 3000;

bool mulaiKamera() {
  camera_config_t config = {};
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
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST;
  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;   // 640x480, cukup untuk dikenali
    config.jpeg_quality = 12;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_QVGA;  // 320x240 tanpa PSRAM
    config.jpeg_quality = 15;
    config.fb_count = 1;
  }
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera gagal mulai, kode 0x%x\n", err);
    return false;
  }
  return true;
}

bool sambungWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Menyambung WiFi");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi gagal tersambung. Periksa nama dan password.");
    return false;
  }
  Serial.print("WiFi tersambung, IP: ");
  Serial.println(WiFi.localIP());
  return true;
}

String keBase64(const uint8_t *data, size_t panjang) {
  size_t perlu = 0;
  mbedtls_base64_encode(nullptr, 0, &perlu, data, panjang);
  String hasil;
  hasil.reserve(perlu + 1);
  uint8_t *buf = (uint8_t *)malloc(perlu + 1);
  if (!buf) return hasil;
  size_t tertulis = 0;
  if (mbedtls_base64_encode(buf, perlu + 1, &tertulis, data, panjang) == 0) {
    buf[tertulis] = '\0';
    hasil = String((const char *)buf);
  }
  free(buf);
  return hasil;
}

// Ambil teks jawaban pertama dari JSON Gemini tanpa library tambahan.
String ambilTeksJawaban(const String &json) {
  int pos = json.indexOf("\"text\":");
  if (pos < 0) return "";
  int awal = json.indexOf('"', pos + 7);
  if (awal < 0) return "";
  String hasil;
  for (int i = awal + 1; i < (int)json.length(); i++) {
    char c = json[i];
    if (c == '\\' && i + 1 < (int)json.length()) {
      char n = json[++i];
      if (n == 'n') hasil += '\n';
      else if (n == 't') hasil += '\t';
      else hasil += n;
    } else if (c == '"') {
      break;
    } else {
      hasil += c;
    }
  }
  return hasil;
}

void tanyaGemini() {
  digitalWrite(PIN_LED_FLASH, HIGH);  // tanda sedang memotret
  camera_fb_t *fb = esp_camera_fb_get();
  digitalWrite(PIN_LED_FLASH, LOW);
  if (!fb) {
    Serial.println("Gagal mengambil foto.");
    return;
  }
  Serial.printf("Foto diambil: %u byte JPEG. Mengirim ke Gemini...\n",
                (unsigned)fb->len);
  String foto64 = keBase64(fb->buf, fb->len);
  esp_camera_fb_return(fb);
  if (foto64.length() == 0) {
    Serial.println("Gagal mengubah foto ke base64.");
    return;
  }

  String body = "{\"contents\":[{\"parts\":[{\"text\":\"";
  body += PROMPT;
  body += "\"},{\"inline_data\":{\"mime_type\":\"image/jpeg\",\"data\":\"";
  body += foto64;
  body += "\"}}]}]}";
  foto64 = "";  // bebaskan memori sebelum permintaan HTTPS

  WiFiClientSecure client;
  client.setInsecure();  // sederhana untuk belajar; produksi pakai sertifikat CA
  HTTPClient http;
  String url = "https://generativelanguage.googleapis.com/v1beta/models/";
  url += GEMINI_MODEL;
  url += ":generateContent";
  if (!http.begin(client, url)) {
    Serial.println("Gagal membuka sambungan HTTPS.");
    return;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-goog-api-key", GEMINI_API_KEY);
  http.setTimeout(30000);
  int kode = http.POST(body);
  body = "";
  if (kode <= 0) {
    Serial.printf("Permintaan gagal: %s\n", http.errorToString(kode).c_str());
    http.end();
    return;
  }
  String respons = http.getString();
  http.end();
  if (kode != 200) {
    Serial.printf("Gemini menjawab kode %d:\n%s\n", kode, respons.c_str());
    return;
  }
  String jawaban = ambilTeksJawaban(respons);
  Serial.println("----- Jawaban Gemini -----");
  Serial.println(jawaban.length() ? jawaban : "(jawaban kosong)");
  Serial.println("--------------------------");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOMBOL, INPUT_PULLUP);
  pinMode(PIN_LED_FLASH, OUTPUT);
  digitalWrite(PIN_LED_FLASH, LOW);
  if (!mulaiKamera()) return;
  if (!sambungWiFi()) return;
  Serial.println("Siap. Arahkan kamera ke benda, lalu tekan tombol.");
}

void loop() {
  static int keadaanTerakhir = HIGH;
  static unsigned long berubahPada = 0;
  static unsigned long fotoTerakhir = 0;
  int baca = digitalRead(PIN_TOMBOL);
  if (baca != keadaanTerakhir) {
    berubahPada = millis();
    keadaanTerakhir = baca;
  }
  bool ditekan = (baca == LOW) && (millis() - berubahPada > DEBOUNCE_MS);
  if (ditekan && millis() - fotoTerakhir > JEDA_ANTAR_FOTO_MS) {
    fotoTerakhir = millis();
    if (WiFi.status() != WL_CONNECTED) sambungWiFi();
    tanyaGemini();
    Serial.println("Tekan tombol lagi untuk benda berikutnya.");
  }
  delay(10);
}
