#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <ESP8266HTTPClient.h>

// WiFi credentials
const char* ssid = "RiQSPhone";
const char* password = "18273645";

// Firebase endpoint (sesuaikan URL)
const char* firebaseEndpoint = "https://cibiru-create-default-rtdb.asia-southeast1.firebasedatabase.app/sensor/soil.json";

// Pin sensor kelembaban tanah
const int soilPin = A0;  // Sensor analog di pin A0
const int LED = D3;


// Fungsi untuk mengirim data ke Firebase
void sendDataToFirebase(int moistureValue, const String& wetStatus) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String endpoint = firebaseEndpoint;

  String payload = "{\"Kelembapan\": \"" + String(moistureValue) + "\", \"Status Tanah\": \"" + wetStatus + "\"}";

  Serial.println("Sending data to: " + endpoint);
  Serial.println("Payload: " + payload);

  http.begin(client, endpoint);
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.PUT(payload);

  if (httpResponseCode > 0) {
    Serial.println("Response code: " + String(httpResponseCode));
    String response = http.getString();
    Serial.println("Response: " + response);
  } else {
    Serial.println("Error sending data: " + String(httpResponseCode));
  }

  http.end();
}

void setup() {
  Serial.begin(115200);

  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED, HIGH);
    delay(500);
     digitalWrite(LED, LOW);
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi!");
  digitalWrite(LED, HIGH);
}

void loop() {
  int moistureValue = analogRead(soilPin);  
  Serial.print("Soil moisture analog value: ");
  Serial.println(moistureValue);

  // Tentukan status basah atau kering
  String wetStatus;
  if (moistureValue < 400) {
    wetStatus = "Kering";
  } else if (moistureValue < 700) {
    wetStatus = "Lembab";
  } else {
    wetStatus = "Basah";
  }

  // Kirim data ke Firebase
  sendDataToFirebase(moistureValue, wetStatus);

  delay(5000); // Tunggu 5 detik sebelum pembacaan berikutnya
}
