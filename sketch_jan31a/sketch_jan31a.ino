#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#include <DHT.h>

#define WIFI_SSID "Riefsold"
#define WIFI_PASSWORD "12345678"
#define FIREBASE_HOST "kandangapp-bed0f"
#define FIREBASE_AUTH "AIzaSyBkXvLxbF4zcOLGNftbdS72B_B2id2aCDA"
#define DHTPIN D4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

FirebaseData firebaseData;

void setup() {
  Serial.begin(9600);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("Connected to WiFi");

  Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH);
  dht.begin();
}

void loop() {
  delay(2000);

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.print(" %\t");
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" *C");

  Firebase.setFloat(firebaseData, "/sensors/dht/humidity", humidity);
  Firebase.setFloat(firebaseData, "/sensors/dht/temperature", temperature);

  if (firebaseData.httpCode() != 200) {
    Serial.println(firebaseData.errorReason());
  }
}
