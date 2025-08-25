#include <WiFiManager.h>           // WiFi auto connect
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>     // DS18B20
#include <DHT.h>                   // DHT11 / DHT22
#include <Servo.h>
#include "time.h"

// === Firebase Endpoint ===
const char* firebaseEndpoint = "https://chevarium-default-rtdb.asia-southeast1.firebasedatabase.app/chevarium.json";

// === PIN KONFIGURASI ===
#define RELAY_LAMPU_PIN  2
#define RELAY_PUPUK_PIN  4
#define SERVO_PIN        5
#define DS18B20_PIN      13
#define DHT_PIN          14
#define DHT_TYPE         DHT22
#define TDS_PIN          34

// === OBJEK ===
DHT dht(DHT_PIN, DHT_TYPE);
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
Servo servoMotor;

// === WAKTU ===
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600;

bool servoPagi = false;
bool servoSore = false;
bool pupukHarian = false;

// === SETUP WIFI ===
void setupWiFi() {
  WiFiManager wifiManager;
  if (!wifiManager.autoConnect("AutoAquariumAP", "12345678")) {
    Serial.println("Gagal konek WiFi. Restart...");
    ESP.restart();
  }
  Serial.println("WiFi connected. IP: " + WiFi.localIP().toString());
}

// === KIRIM DATA KE FIREBASE ===
void sendDataToFirebase(float suhuAir, float suhuRuangan, float kelembapanRuangan, float ppm, bool statusLampu, bool statusPupuk) {
  WiFiClientSecure client;
  client.setInsecure(); // Abaikan SSL

  HTTPClient http;
  http.begin(client, firebaseEndpoint);
  http.addHeader("Content-Type", "application/json");

  String payload = "{";
  payload += "\"SuhuAir\": \"" + String(suhuAir, 2) + "\",";
  payload += "\"SuhuRuangan\": \"" + String(suhuRuangan, 2) + "\",";
  payload += "\"KelembapanRuangan\": \"" + String(kelembapanRuangan, 1) + "\",";
  payload += "\"PPM\": \"" + String(ppm, 1) + "\",";
  payload += "\"Lampu\": \"" + String(statusLampu ? "ON" : "OFF") + "\",";
  payload += "\"Pupuk\": \"" + String(statusPupuk ? "ON" : "OFF") + "\"";
  payload += "}";

  Serial.println("Mengirim ke Firebase: " + payload);

  int response = http.PUT(payload);
  if (response > 0) {
    Serial.println("Firebase response: " + String(response));
    Serial.println(http.getString());
  } else {
    Serial.println("Gagal kirim: " + String(response));
  }

  http.end();
}


void setup() {
  Serial.begin(115200);
  pinMode(RELAY_LAMPU_PIN, OUTPUT);
  pinMode(RELAY_PUPUK_PIN, OUTPUT);
  digitalWrite(RELAY_LAMPU_PIN, LOW);
  digitalWrite(RELAY_PUPUK_PIN, LOW);

  servoMotor.attach(SERVO_PIN);
  servoMotor.write(0);

  setupWiFi();
  configTime(gmtOffset_sec, 0, ntpServer);

  dht.begin();
  ds18b20.begin();
}

void loop() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Waktu NTP gagal didapat.");
    delay(1000);
    return;
  }

  int jam = timeinfo.tm_hour;
  int menit = timeinfo.tm_min;

  // === 1. Kontrol Lampu ===
  if ((jam >= 10 && jam < 16) || (jam >= 22 || jam < 4)) {
    digitalWrite(RELAY_LAMPU_PIN, HIGH); // Nyalakan lampu
  } else {
    digitalWrite(RELAY_LAMPU_PIN, LOW);  // Matikan lampu
  }

  // === 2. Pupuk otomatis jam 08:00 ===
  if (jam == 8 && menit == 0 && !pupukHarian) {
    digitalWrite(RELAY_PUPUK_PIN, HIGH);
    delay(5000);
    digitalWrite(RELAY_PUPUK_PIN, LOW);
    pupukHarian = true;
  }
  if (jam != 8) pupukHarian = false;

  // === 3. Servo pakan ikan ===
  if (jam == 10 && menit == 0 && !servoPagi) {
    servoMotor.write(90); delay(1000); servoMotor.write(0);
    servoPagi = true;
  }
  if (jam == 16 && menit == 0 && !servoSore) {
    servoMotor.write(90); delay(1000); servoMotor.write(0);
    servoSore = true;
  }
  if (jam != 10) servoPagi = false;
  if (jam != 16) servoSore = false;

  // === 4. Baca sensor ===
  ds18b20.requestTemperatures();
  float suhuAir = ds18b20.getTempCByIndex(0);
  float suhuRuangan = dht.readTemperature();
  float kelembapan = dht.readHumidity();

  int tdsADC = analogRead(TDS_PIN);
  float tegangan = tdsADC * 3.3 / 4095.0;
  float ppm = (133.42 * tegangan * tegangan * tegangan - 255.86 * tegangan * tegangan + 857.39 * tegangan) * 0.5;

  // === Status relay ===
  bool statusLampu = digitalRead(RELAY_LAMPU_PIN);
  bool statusPupuk = digitalRead(RELAY_PUPUK_PIN);

  // === Kirim ke Firebase ===
  sendDataToFirebase(suhuAir, suhuRuangan, kelembapan, ppm, statusLampu, statusPupuk);
  
  delay(5000);  // Update setiap 5 detik
}
