#include <WiFiS3.h>
#include <ArduinoHttpClient.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>
#include <math.h>

char ssid[] = "Oppo Reno 2F";
char pass[] = "poiuytrewq";
char server[] = "http://192.168.1.32:5000/api/sensor/data";
int port = 5000;

WiFiClient wifi;
HttpClient client = HttpClient(wifi, server, port);

Adafruit_MPU6050 mpu;
TinyGPSPlus gps;
SoftwareSerial gpsSerial(0, 1); // RX, TX

unsigned long lastSend = 0;
const unsigned long interval = 3000;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600);
  Wire.begin();

  if (!mpu.begin()) {
    Serial.println("MPU6050 gagal.");
    while (1);
  }

  Serial.print("Menghubungkan ke WiFi...");
  while (WiFi.begin(ssid, pass) != WL_CONNECTED) {
    delay(1000); Serial.print(".");
  }

  Serial.println("\nWiFi terhubung.");
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (millis() - lastSend >= interval) {
    lastSend = millis();

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    float lat = gps.location.isValid() ? gps.location.lat() : 0.0;
    float lng = gps.location.isValid() ? gps.location.lng() : 0.0;

    String kondisi = determineRoadCondition(a.acceleration.x, a.acceleration.y);
    String kodeData = "kode_" + String(random(10000, 99999));

    printSensorData(a, g, lat, lng, kondisi);

    String json = "{";
    json += "\"kode_data\":\"" + kodeData + "\",";
    json += "\"nama_jalan\":\"Jalan Telekomunikasi no.1\",";
    json += "\"kondisi\":\"" + kondisi + "\",";
    json += "\"created_at\":\"1970-01-01T00:00:00\",";
    json += "\"acceleration_x\":" + String(a.acceleration.x, 2) + ",";
    json += "\"acceleration_y\":" + String(a.acceleration.y, 2) + ",";
    json += "\"acceleration_z\":" + String(a.acceleration.z, 2) + ",";
    json += "\"gyro_x\":" + String(g.gyro.x, 2) + ",";
    json += "\"gyro_y\":" + String(g.gyro.y, 2) + ",";
    json += "\"gyro_z\":" + String(g.gyro.z, 2) + ",";
    json += "\"latitude\":" + String(lat, 6) + ",";
    json += "\"longitude\":" + String(lng, 6);
    json += "}";

    client.beginRequest();
    client.post("/api/sensor/data");
    client.sendHeader("Content-Type", "application/json");
    client.sendHeader("Content-Length", json.length());
    client.beginBody();
    client.print(json);
    client.endRequest();

    int status = client.responseStatusCode();
    String response = client.responseBody();
    Serial.print("Status: "); Serial.println(status);
    Serial.println("Response: " + response);
  }
}

String determineRoadCondition(float ax, float ay) {
  float h = sqrt(ax * ax + ay * ay);
  if (h < 0.5) return "tidak_rusak";
  else if (h < 1.5) return "rusak_ringan";
  else if (h < 3.0) return "rusak_sedang";
  else return "rusak_berat";
}

void printSensorData(sensors_event_t a, sensors_event_t g, float lat, float lng, String kondisi) {
  Serial.println("--- Data Sensor ---");
  Serial.print("Accelerometer: ");
  Serial.print("X="); Serial.print(a.acceleration.x); Serial.print(" ");
  Serial.print("Y="); Serial.print(a.acceleration.y); Serial.print(" ");
  Serial.print("Z="); Serial.println(a.acceleration.z);

  Serial.print("Gyroscope: ");
  Serial.print("X="); Serial.print(g.gyro.x); Serial.print(" ");
  Serial.print("Y="); Serial.print(g.gyro.y); Serial.print(" ");
  Serial.print("Z="); Serial.println(g.gyro.z);

  Serial.print("Latitude: "); Serial.println(lat, 6);
  Serial.print("Longitude: "); Serial.println(lng, 6);
  Serial.print("Kondisi Jalan: "); Serial.println(kondisi);
  Serial.println("--------------------");
}