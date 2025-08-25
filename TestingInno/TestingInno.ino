const int trigPin = 9;
const int echoPin = 10;
const int relayPin = 7; // Pin untuk relay
long duration;
int distance;

void setup() {
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(relayPin, OUTPUT); // Set relay sebagai output
  digitalWrite(relayPin, LOW); // Pastikan relay awalnya mati
}

void loop() {
  // Memulai pengukuran jarak
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Menghitung durasi dan jarak
  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.0344 / 2;

  // Menampilkan jarak di Serial Monitor
  Serial.print("Jarak: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Logika untuk relay
  if (distance <= 50) { // Jika jarak kurang dari atau sama dengan 50 cm
    digitalWrite(relayPin, HIGH); // Aktifkan relay
    Serial.println("Relay ON");
  } else {
    digitalWrite(relayPin, LOW); // Matikan relay
    Serial.println("Relay OFF");
  }

  delay(500); // Delay untuk pembacaan berikutnya
}
