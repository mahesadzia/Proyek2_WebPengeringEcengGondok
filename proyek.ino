#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <DHT.h>
#include <ArduinoJson.h>

// ====== ISI SESUAI KONDISIMU ======
const char* WIFI_SSID = "Mahasiswa";
const char* WIFI_PASS = "@Polindra2026";
const char* SERVER_URL = "http://10.0.166.222:8000/api/sensor";
const char* API_TOKEN = "5b20eea1b9fdcb6080f88d5b2659a814";
const char* KODE_PERANGKAT = "ESP-001";

#define DHT_PIN 4
#define DHT_TYPE DHT11   // Ubah ke DHT22 jika memakai sensor DHT22
const unsigned long INTERVAL_MS = 5000;

#define PIN_HEATER 26        // Sesuaikan dengan wiring relay
#define PIN_KIPAS 27
#define RELAY_NYALA LOW      // Ganti ke HIGH jika relay aktif HIGH
#define RELAY_MATI HIGH      // Kebalikan dari RELAY_NYALA
const float SUHU_MAKS = 45.0;  // Heater dipaksa mati (DHT11 hanya sampai 50 C)
// ==================================

DHT dht(DHT_PIN, DHT_TYPE);
unsigned long waktuTerakhirKirim = 0;
bool heaterNyala = false;
bool kipasNyala = false;

void aturRelay(bool heater, bool kipas) {
  heaterNyala = heater;
  kipasNyala = kipas;
  digitalWrite(PIN_HEATER, heater ? RELAY_NYALA : RELAY_MATI);
  digitalWrite(PIN_KIPAS, kipas ? RELAY_NYALA : RELAY_MATI);
}

void sambungWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  aturRelay(false, false);  // Tanpa koneksi, alat dimatikan demi keamanan

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(500);

  Serial.print("Menyambung ke WiFi ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long mulai = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - mulai > 15000) {
      Serial.println("Belum tersambung, reset koneksi WiFi...");
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
      delay(1000);
      WiFi.mode(WIFI_STA);
      delay(500);
      WiFi.begin(WIFI_SSID, WIFI_PASS);
      mulai = millis();
    }
    delay(500);
  }

  Serial.print("Terhubung. IP ESP32: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  digitalWrite(PIN_HEATER, RELAY_MATI);
  digitalWrite(PIN_KIPAS, RELAY_MATI);
  pinMode(PIN_HEATER, OUTPUT);
  pinMode(PIN_KIPAS, OUTPUT);
  delay(500);
  dht.begin();
  sambungWiFi();
}

void loop() {
  sambungWiFi();

  if (millis() - waktuTerakhirKirim < INTERVAL_MS) {
    delay(50);
    return;
  }
  waktuTerakhirKirim = millis();

  float kelembaban = dht.readHumidity();
  float suhu = dht.readTemperature();

  if (isnan(suhu) || isnan(kelembaban)) {
    Serial.println("Gagal membaca sensor DHT. Cek kabel, pin, dan jenis sensor (DHT11/DHT22).");
    aturRelay(false, kipasNyala);
    delay(2000);
    return;
  }

  if (suhu >= SUHU_MAKS) aturRelay(false, kipasNyala);

  float suhuBulat = round(suhu * 10.0) / 10.0;
  float kelembabanBulat = round(kelembaban * 10.0) / 10.0;

  JsonDocument doc;
  doc["kode_perangkat"] = KODE_PERANGKAT;
  doc["suhu"] = suhuBulat;
  doc["kelembaban"] = kelembabanBulat;
  doc["heater"] = heaterNyala;
  doc["kipas"] = kipasNyala;

  String payload;
  serializeJson(doc, payload);

  WiFiClient client;
  WiFiClientSecure clientAman;
  clientAman.setInsecure();  // Terenkripsi, tetapi sertifikat server tidak diverifikasi
  HTTPClient http;

  bool pakaiHttps = String(SERVER_URL).startsWith("https://");
  bool siap = pakaiHttps ? http.begin(clientAman, SERVER_URL) : http.begin(client, SERVER_URL);

  if (!siap) {
    aturRelay(false, false);
    Serial.println("Gagal mengirim: tidak bisa menginisialisasi HTTPClient");
    return;
  }

  http.setTimeout(10000);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-IOT-TOKEN", API_TOKEN);

  int httpCode = http.POST(payload);

  if (httpCode > 0) {
    String respon = http.getString();
    Serial.printf("Suhu %.1f C | Kelembaban %.1f %% -> HTTP %d\n", suhuBulat, kelembabanBulat, httpCode);
    Serial.println(respon);

    JsonDocument balasan;
    if (httpCode == 201 && !deserializeJson(balasan, respon)) {
      bool heater = balasan["perintah"]["heater"] | false;
      bool kipas = balasan["perintah"]["kipas"] | false;
      aturRelay(heater && suhu < SUHU_MAKS, kipas);
    } else {
      aturRelay(false, false);
    }
  } else {
    aturRelay(false, false);
    Serial.printf("Gagal mengirim: %s\n", http.errorToString(httpCode).c_str());
  }

  http.end();
}