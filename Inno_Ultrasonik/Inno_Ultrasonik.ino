#include <DHT.h>
#include <WiFiUdp.h>
#include <Arduino.h>
#include <NTPClient.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>
#include <ESP8266WiFi.h>
#include <MQUnifiedsensor.h>
#include <ESP8266HTTPClient.h>
#include <LiquidCrystal_I2C.h>
#include <WiFiClientSecureBearSSL.h>

#define DHTPIN 14       // D5
#define DHTTYPE DHT21   // AM2301

#define RELAY1_PIN 5    // D1
#define RELAY2_PIN 4    // D2

#define MQ135_PIN A0    // Analog Pin

DHT dht(DHTPIN, DHTTYPE);

unsigned long iInitA = 0;
unsigned long iInitB = 0;
const long iGet = 1000;
const long iPost = 300000;

const long iGet = 2000;
const long iPost = 50000;

String _baseURL = "https://dev-moonitoring.riset-d3rpla.com/api/v1";

String _getControlURL = _baseURL + "/devices/controller/current-devices";
String _updateDashboardURL = _baseURL + "/dashboard/update";
String _postSensorURL = _baseURL + "/devices/sensor/add";

String _token = "Bearer 5|u2i4KStT8rsmoggUkgzLAzEzNajXQaUhTpo7O2T2516979db";

String projectName = "MooNitoring"; 
String devicesName = "Point C";

WiFiManager wifiManager;

LiquidCrystal_I2C lcd(0x27, 16, 2);

HTTPClient http;
BearSSL::WiFiClientSecure client;

void readSensor(float humidity, float temperature, int ammonia) {
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("DHT22 failed");

    return;
  } else {
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" °C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  }

  // Print data ke LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Hum:");
  lcd.print(humidity);
  lcd.print(" %");

  lcd.setCursor(0, 1);
  lcd.print("Temp:");
  lcd.print(temperature);
  lcd.print(" °C");

  lcd.setCursor(11, 0);
  lcd.print(amonia);

  Serial.print("Ammonia: ");
  Serial.print(ammonia);
  Serial.println(" ppm");

  Serial.println("\n");
}

void getControl() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Getting GET request...");

    http.begin(client, _getControlURL);
    http.addHeader("Authorization", _token);
    
    int httpCode = http.GET();

    if (httpCode > 0) {
      DynamicJsonDocument jsonDocument(1024);
      DeserializationError error = deserializeJson(jsonDocument, http.getString());

      if (error) {
        Serial.print("JSON parsing failed: ");
        Serial.println(error.c_str());
      } else {
        // Extracted Payload JSON
        JsonObject data = jsonDocument["data"];
        bool automatic = data["automatic"];
        bool blower = data["blower"];
        bool heater = data["heater"];

        if (automatic == true) {
          float temperature = dht.readTemperature();
          int ammonia = analogRead(MQ135_PIN);

          if (temperature > 30 || ammonia > 20) {
            Serial.println("Kipas ON");
            digitalWrite(RELAY1_PIN, LOW);
          } else {
            Serial.println("Kipas OFF");
            digitalWrite(RELAY1_PIN, HIGH);
          }

          if (temperature < 23) {
            Serial.println("Heater ON");
            digitalWrite(RELAY2_PIN, LOW);
          } else {
            Serial.println("Heater OFF");
            digitalWrite(RELAY2_PIN, HIGH);
          }
        } else {
          if (blower == true) {
            digitalWrite(RELAY1_PIN, LOW);
          } else {
            digitalWrite(RELAY1_PIN, HIGH);
          }

          if (heater == true) {
            digitalWrite(RELAY2_PIN, LOW);
          } else {
            digitalWrite(RELAY2_PIN, HIGH);
          }
        }

        Serial.println("Automatic: " + String(automatic));
        Serial.println("Blower: " + String(blower));
        Serial.println("Heater: " + String(heater));

        Serial.println("\n");
      }
    } else {
      Serial.print("HTTP Error code: ");
      Serial.println(httpCode);
    }

    http.end();
  }
}

void updateDashboard(float temperature, float humidity, int ammonia) {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Sending UPDATE request...");

    http.begin(client, _updateDashboardURL);
    http.addHeader("Authorization", _token);
    http.addHeader("Content-Type", "application/json");

    char bufferTemp[10];
    dtostrf(temperature, 6, 2, bufferTemp);

    char bufferHumid[10];
    dtostrf(humidity, 6, 2, bufferHumid);

    char bufferAmonia[10];
    dtostrf(ammonia, 6, 2, bufferAmonia);

    // Create Payload JSON
    StaticJsonDocument<201> jsonDocumentUPDATE;
    jsonDocumentUPDATE["temperature"] = bufferTemp;
    jsonDocumentUPDATE["humidity"] = bufferHumid;
    jsonDocumentUPDATE["ammonia"] = bufferAmonia;

    String jsonStringUPDATE;
    serializeJson(jsonDocumentUPDATE, jsonStringUPDATE);

    Serial.println("JSON Payload:");
    Serial.println(jsonStringUPDATE);

    int httpCodeUPDATE = http.POST(jsonStringUPDATE);

    Serial.print("HTTP Response Code: ");
    Serial.println(httpCodeUPDATE);

    if (httpCodeUPDATE > 0) {
      DynamicJsonDocument jsonDocumentResponse(1024);
      DeserializationError error = deserializeJson(jsonDocumentResponse, http.getString());

      if (error) {
        Serial.print("JSON parsing failed: ");
        Serial.println(error.c_str());
      } else {
        Serial.println("UPDATE request successful");

        Serial.println("\n");
      }
    } else {
      Serial.print("HTTP Error code: ");
      Serial.println(httpCodeUPDATE);
    }
  }
}

void postData(float temperature, float humidity, int ammonia) {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Sending POST request...");

    http.begin(client, _postSensorURL);
    http.addHeader("Authorization", _token);
    http.addHeader("Content-Type", "application/json");

    char bufferTemp[10];
    dtostrf(temperature, 6, 2, bufferTemp);

    char bufferHumid[10];
    dtostrf(humidity, 6, 2, bufferHumid);

    char bufferAmonia[10];
    dtostrf(ammonia, 6, 2, bufferAmonia);

    // Create Payload JSON
    StaticJsonDocument<201> jsonDocumentPOST;
    jsonDocumentPOST["temperature"] = bufferTemp;
    jsonDocumentPOST["humidity"] = bufferHumid;
    jsonDocumentPOST["ammonia"] = bufferAmonia;

    String jsonStringPOST;
    serializeJson(jsonDocumentPOST, jsonStringPOST);

    Serial.println("JSON Payload:");
    Serial.println(jsonStringPOST);

    int httpCodePOST = http.POST(jsonStringPOST);

    Serial.print("HTTP Response Code: ");
    Serial.println(httpCodePOST);

    if (httpCodePOST > 0) {
      DynamicJsonDocument jsonDocumentResponse(1024);
      DeserializationError error = deserializeJson(jsonDocumentResponse, http.getString());

      if (error) {
        Serial.print("JSON parsing failed: ");
        Serial.println(error.c_str());
      } else {
        Serial.println("POST request successful");
      }
    } else {
      Serial.print("HTTP Error code: ");
      Serial.println(httpCodePOST);
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  // SETUP WIFI
  WiFi.mode(WIFI_STA);

  // LCD init
  lcd.init();
  lcd.backlight();
  lcd.setBacklight(HIGH);

  // Networking
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting...");

  if (!wifiManager.autoConnect("Moo Nitoring", "123456789")) {
    Serial.println("Failed to Connect");
    wifiManager.resetSettings();
    ESP.restart();
  }

  Serial.println("WiFi Connected");

  String ssid = WiFi.SSID();
  String pass = WiFi.psk();

  Serial.print("SSID: ");
  Serial.println(ssid);
  Serial.print("Password: ");
  Serial.println(pass);

  Serial.println("WiFi connected");
  Serial.println("Connected!");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connected!");

  // SETUP RELAY
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);

  // SETUP MQ135
  pinMode(MQ135_PIN, INPUT);

  // SETUP DHT
  dht.begin();

  // SETUP SSL
  client.setInsecure();

  Serial.println("SETUP SELESAI");
}

void loop() {
  unsigned long currentMillis = millis();

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  int ammonia = analogRead(MQ135_PIN);

  if(currentMillis - iInitA >= iGet) {
    iInitA = currentMillis;

    readSensor(humidity, temperature, ammonia);

    getControl();
    updateDashboard(temperature, humidity, ammonia);
  }


  if (currentMillis - iInitB >= iPost) {
    iInitB = currentMillis;

    postData(temperature, humidity, ammonia);
  }
}