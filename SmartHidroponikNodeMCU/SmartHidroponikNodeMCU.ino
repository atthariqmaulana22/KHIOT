#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Inisialisasi LCD, alamat 0x27 atau 0x3F tergantung modul yang Anda gunakan
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Definisi untuk sensor DHT
#define DHTPIN D4      // Pin data DHT22 terhubung ke GPIO D4 (sesuaikan jika berbeda)
#define DHTTYPE DHT11  // Jenis sensor DHT yang digunakan
DHT dht(DHTPIN, DHTTYPE);

// Pin input dari sensor TDS (misal A0 untuk analog input)
#define TDS_PIN A0

float tdsOffset = 2.0;  // Sesuaikan dengan hasil pengujian, misalnya 2.0 untuk mengimbangi -2 PPM

void setup() {  
  // Inisialisasi LCD
  lcd.init();
  lcd.begin(16, 2);
  lcd.backlight();
  
  // Inisialisasi DHT
  dht.begin();
  
  // Inisialisasi Serial Monitor (untuk debugging jika diperlukan)
  Serial.begin(115200);
}

void loop() {
  // Membaca nilai suhu dari DHT22
  float suhu = dht.readTemperature(); // Membaca suhu dalam Celsius
  
  // Membaca nilai TDS dari sensor (analog input A0)
  int tdsValue = analogRead(TDS_PIN);   
  
  // Konversi nilai analog TDS ke PPM (sesuaikan rumus jika diperlukan)
  float voltage = tdsValue * (3.3 / 1023.0); // Mengkonversi ke tegangan (asumsi 3.3V)
  float tdsPPM = (voltage * 133.42) + (5.54 * voltage * voltage) - 8.19; // Formula estimasi TDS

  // Tambahkan offset
  tdsPPM += tdsOffset;
  
  // Pastikan nilai tidak menjadi negatif
  if (tdsPPM < 0) {
    tdsPPM = 0;
  }
  
  // Menampilkan data pada LCD
  lcd.clear();
  lcd.setCursor(0, 0); // Baris pertama
  lcd.print("PPM: ");
  lcd.print(tdsPPM, 0); // Menampilkan angka PPM tanpa desimal
  // lcd.print(" PPM");

  lcd.setCursor(0, 1); // Baris kedua
  lcd.print("Suhu: ");
  lcd.print(suhu, 1);  // Menampilkan suhu dengan 1 angka desimal
  lcd.print(" C");

  // Menunggu 2 detik sebelum memperbarui data
  delay(2000);
}
