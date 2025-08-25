// Konfigurasi pin sensor TDS
int tdsPin = A0; // Pin analog untuk sensor TDS
float voltage;
float tdsValue;
float ecValue;

void setup() {
  Serial.begin(115200);
}

void loop() {
  // Baca nilai tegangan dari sensor TDS (0 - 1023)
  int sensorValue = analogRead(tdsPin);

  // Konversi nilai analog ke tegangan (NodeMCU menggunakan 3.3V)
  voltage = sensorValue * (3.3 / 1023.0);

  // Hitung nilai TDS (ppm) menggunakan rumus
  // 133.42 * V^3 - 255.86 * V^2 + 857.39 * V
  tdsValue = (133.42 * voltage * voltage * voltage) - (255.86 * voltage * voltage) + (857.39 * voltage);

  // Hitung nilai EC (Electrical Conductivity)
  ecValue = tdsValue / 2;

  // Tampilkan hasil pada Serial Monitor
  Serial.print("Voltage: ");
  Serial.print(voltage, 2);
  Serial.print(" V | TDS: ");
  Serial.print(tdsValue, 2);
  Serial.print(" ppm | EC: ");
  Serial.print(ecValue, 2);
  Serial.println(" uS/cm");

  delay(1000); // Tunggu 1 detik sebelum pembacaan berikutnya
}
