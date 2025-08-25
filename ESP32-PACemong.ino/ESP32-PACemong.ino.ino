#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include <math.h>

// MPU6050
Adafruit_MPU6050 mpu;

// GPS
TinyGPSPlus gps;
HardwareSerial gpsSerial(1); // Gunakan UART1 (RX=16, TX=17)

const char* ssid = "Oppo Reno 2F";
const char* password = "poiuytrewq";
const char* serverName = "http://192.168.1.32:5000/api/sensor/data";

unsigned long lastSend = 0;
const unsigned long interval = 5000;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 0, 1); // RX, TX

  Wire.begin();
  if (!mpu.begin()) {
    Serial.println("MPU6050 tidak ditemukan!");
    while (1);
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Menghubungkan ke WiFi...");
  }

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("ESP32 siap.");
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (millis() - lastSend >= interval) {
    lastSend = millis();

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    float ax = a.acceleration.x;
    float ay = a.acceleration.y;
    float az = a.acceleration.z;
    float gx = g.gyro.x;
    float gy = g.gyro.y;
    float gz = g.gyro.z;

    float lat = gps.location.isValid() ? gps.location.lat() : 0.0;
    float lng = gps.location.isValid() ? gps.location.lng() : 0.0;

    String kondisi = determineRoadCondition(ax, ay);
    String createdAt = getTimestamp();
    String kodeData = "kode_" + String(random(10000, 99999));

    String json = "{";
    json += "\"kode_data\":\"" + kodeData + "\",";
    json += "\"nama_jalan\":\"Jalan Telekomunikasi no.1\",";
    json += "\"kondisi\":\"" + kondisi + "\",";
    json += "\"created_at\":\"" + createdAt + "\",";
    json += "\"acceleration_x\":" + String(ax, 2) + ",";
    json += "\"acceleration_y\":" + String(ay, 2) + ",";
    json += "\"acceleration_z\":" + String(az, 2) + ",";
    json += "\"gyro_x\":" + String(gx, 2) + ",";
    json += "\"gyro_y\":" + String(gy, 2) + ",";
    json += "\"gyro_z\":" + String(gz, 2) + ",";
    json += "\"latitude\":" + String(lat, 6) + ",";
    json += "\"longitude\":" + String(lng, 6);
    json += "}";

    Serial.println("Mengirim: " + json);
    sendToAPI(json);
  }
}

String determineRoadCondition(float ax, float ay) {
  float horizontal = sqrt(ax * ax + ay * ay);
  if (horizontal < 0.5) return "tidak_rusak";
  else if (horizontal < 1.5) return "rusak_ringan";
  else if (horizontal < 3.0) return "rusak_sedang";
  else return "rusak_berat";
}

String getTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "1970-01-01T00:00:00";
  char buffer[25];
  strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &timeinfo);
  return String(buffer);
}

void sendToAPI(String json) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverName);
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(json);
    Serial.print("Status: "); Serial.println(code);
    Serial.println("Respon: " + http.getString());
    http.end();
  }
}
