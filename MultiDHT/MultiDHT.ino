#include <ESP8266WiFi.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>

// Konfigurasi DHT21
#define DHTPIN D4
#define DHTTYPE DHT21 
DHT dht(DHTPIN, DHTTYPE);

// Konfigurasi MQ-135
#define MQ135PIN A0
float R0 = 10;      // KALIBRASI

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Kalibrasi MQ-135
  Serial.println("Kalibrasi MQ-135...");
  R0 = MQ135_calibration();
  Serial.print("Nilai R0: ");
  Serial.println(R0);
}

void loop() {
  // Baca data dari DHT21
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  // Cek apakah pembacaan valid
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  // Baca data dari MQ-135
  int mq135ADC = analogRead(MQ135PIN);
  float rs = ((1023.0 / mq135ADC) - 1.0) * R0; 
  float ratio = rs / R0; 
  float ppm_ammonia = MQ135_getPPM(ratio); 

  // Tampilkan hasil
  Serial.print("Suhu: ");
  Serial.print(temperature);
  Serial.print(" °C, Kelembapan: ");
  Serial.print(humidity);
  Serial.print(" %, Amonia: ");
  Serial.print(ppm_ammonia);
  Serial.println(" ppm");

  // Kontrol Blower dan Heater
  if (temperature > 28 || ppm_ammonia > 450) {
    Serial.println("Blower nyala");
  }
  else if (temperature < 23) {
    Serial.println("Heater nyala");
  }
  else if (temperature < 23 && ppm_ammonia > 450) {
    Serial.println("Blower + Heater nyala");
  }
  

  delay(2000); // Delay 2 detik
}

// Fungsi kalibrasi MQ-135
float MQ135_calibration() {
  int val = 0;
  for (int i = 0; i < 100; i++) {
    val += analogRead(MQ135PIN);
    delay(50);
  }
  val = val / 100;
  float rs = ((1023.0 / val) - 1.0) * R0;
  return rs / 9.83; // 9.83 = konstanta
}

// Convert ke PPM
float MQ135_getPPM(float ratio) {
  return pow(10, ((log10(ratio) - 0.4) / -0.42));
}
