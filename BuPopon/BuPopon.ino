#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Inisialisasi LCD I2C (alamat 0x27 atau 0x3F tergantung modul Anda)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Konfigurasi pin sensor TDS
int tdsPin = A0; // Pin analog untuk sensor TDS
float voltage;
float tdsValue;

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.print("TDS Sensor Ready");
  delay(2000);
  lcd.clear();
}

void loop() {
  // Baca nilai tegangan dari sensor TDS (0 - 1023)
  int sensorValue = analogRead(tdsPin);

  // Konversi nilai analog ke tegangan (NodeMCU menggunakan 3.3V)
  voltage = sensorValue * (3.3 / 1023.0);

  // Hitung nilai TDS (ppm) menggunakan rumus
  tdsValue = (133.42 * voltage * voltage * voltage) - (255.86 * voltage * voltage) + (857.39 * voltage);

  // Tampilkan hasil pada Serial Monitor
  Serial.print("TDS: ");
  Serial.print(tdsValue);
  Serial.println(" ppm");

  // Tampilkan hasil pada LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Nutrisi: ");
  lcd.print(tdsValue);


  delay(1000); // Tunggu 1 detik sebelum pembacaan berikutnya
}
