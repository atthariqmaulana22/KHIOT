#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <FirebaseESP8266.h>
#include <ESP8266WiFi.h>

#define FIREBASE_HOST "https://khiot-27bac-default-rtdb.firebaseio.com"
#define FIREBASE_AUTH "AIzaSyCgpMhJ7uhr83DIXIo1XBZVKH0286Ft0qM"
#define WIFI_SSID "Riefsold"
#define WIFI_PASSWORD "12345678"

LiquidCrystal_I2C lcd(0x27, 16, 2);
int sensorPin = 7;
int sensorValue;

// Objek Firebase
FirebaseData firebaseData;

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();

  pinMode(sensorPin, INPUT);

  lcd.setCursor(0, 0);
  lcd.print("STATUS");

  // Koneksi ke WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");

  // Koneksi ke Firebase
  Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH);
  Firebase.reconnectWiFi(true);
}

void loop() {
  // Membaca status digital dari sensor
  sensorValue = digitalRead(sensorPin);

  // Menampilkan hasil di Serial Monitor dan LCD
  if (sensorValue == 0) {
    Serial.println("Tidak ada air");
    lcd.setCursor(0, 1);
    lcd.print("No Water     ");
    // Mengirim data ke Firebase
    Firebase.setString(firebaseData, "/water_status", "No Water");
  } else {
    Serial.println("Air Terdeteksi");
    lcd.setCursor(0, 1);
    lcd.print("Water Detected");
    // Mengirim data ke Firebase
    Firebase.setString(firebaseData, "/water_status", "Water Detected");
  }
  delay(500);
}
