// Pin yang terhubung ke relay
const int relay1Pin = D1; // Sesuaikan pin ini sesuai dengan pin yang kamu gunakan untuk relay 1
const int relay2Pin = D2; // Sesuaikan pin ini sesuai dengan pin yang kamu gunakan untuk relay 2

void setup() {
  // Inisialisasi pin relay sebagai output
  pinMode(relay1Pin, OUTPUT);
  pinMode(relay2Pin, OUTPUT);
  
  // Mematikan kedua relay pada saat awal
  digitalWrite(relay1Pin, LOW);
  digitalWrite(relay2Pin, LOW);
}

void loop() {
  // Menghidupkan relay 1
  digitalWrite(relay1Pin, HIGH);
  delay(1000); // Relay 1 hidup selama 1 detik
  
  // Mematikan relay 1 dan menghidupkan relay 2
  digitalWrite(relay1Pin, LOW);
  digitalWrite(relay2Pin, HIGH);
  delay(1000); // Relay 2 hidup selama 1 detik
  
  // Mematikan relay 2
  digitalWrite(relay2Pin, LOW);
  delay(1000); // Kedua relay mati selama 1 detik
}
