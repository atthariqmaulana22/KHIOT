#include <WiFiS3.h>
#include "WiFiSSLClient.h"
#include <ArduinoHttpClient.h> // Library to simplify HTTP fetching on Arduino (https://github.com/arduino-libraries/ArduinoHttpClient)
#include <ArduinoJson.h> // ArduinoJson - https://arduinojson.org
#include "DHT.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define DHTPIN D2         // Digital pin connected to the DHT sensor
#define DHTTYPE DHT11    // DHT 11
#define TdsSensorPin A0
#define FlowSensorPin1 D1 // Digital pin connected to the first water flow sensor
#define FlowSensorPin2 D3 // Digital pin connected to the second water flow sensor
#define FlowSensorPin3 D6 // Digital pin connected to the third water flow sensor
#define VREF 5.0         // Analog reference voltage (Volt) of the ADC
#define SCOUNT 30        // Sum of sample points

DHT dht(DHTPIN, DHTTYPE);

// Define LCD size and address
LiquidCrystal_I2C lcd(0x27, 16, 2); // Adjust the address 0x27 if needed

int analogBuffer[SCOUNT];    // Store the analog values in the array, read from ADC
int analogBufferTemp[SCOUNT];
int analogBufferIndex = 0;
float averageVoltage = 0;
float tdsValue = 0;

volatile int flowPulseCount1 = 0;
volatile int flowPulseCount2 = 0;
volatile int flowPulseCount3 = 0;

float flowRate1 = 0.0;
float flowRate2 = 0.0;
float flowRate3 = 0.0;

unsigned long oldTime = 0;
unsigned long previousMillis = 0;  // Will store last time data was sent
const long interval = 15000;  // Interval at which to send data (15 seconds)

const char ssid[] = "Upi";
const char pass[] = "marimoto";
String ssid_string = ssid;

// Database url with "europe-west1" region
String serverAddress = "smart-hidroponik-24d89-default-rtdb.asia-southeast1.firebasedatabase.app";
// HTTPS port
int port = 443;
// Database path
String path = "/kebuns/kebun 1.json";

WiFiSSLClient wifi;
HttpClient client = HttpClient(wifi, serverAddress, port);

int status = WL_IDLE_STATUS;

// Custom Char
byte customChar[] = {
  B00000,
  B01110,
  B10001,
  B00100,
  B01010,
  B00000,
  B00100,
  B00000
};

void setup() {
  Serial.begin(9600);

  lcd.begin(16, 2);
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Menghubungkan");
  lcd.setCursor(0, 1);
  lcd.print("ke WiFi " + ssid_string);
  connectToWiFi(); // Call function to connect to WiFi

  // create a new character
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Berhasil");
  lcd.setCursor(0, 1);
  lcd.print("Terhubung!");
  delay(1000);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Nutrisi:");
  lcd.createChar(0, customChar);
  lcd.setCursor(15, 0);
  lcd.write(0);

  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  dht.begin();
  pinMode(TdsSensorPin, INPUT);
  pinMode(FlowSensorPin1, INPUT_PULLUP);
  pinMode(FlowSensorPin2, INPUT_PULLUP); // Set pin for the second sensor
  pinMode(FlowSensorPin3, INPUT_PULLUP); // Set pin for the third sensor

  attachInterrupt(digitalPinToInterrupt(FlowSensorPin1), flowSensorISR1, FALLING);
  attachInterrupt(digitalPinToInterrupt(FlowSensorPin2), flowSensorISR2, FALLING); // Interrupt for second sensor
  attachInterrupt(digitalPinToInterrupt(FlowSensorPin3), flowSensorISR3, FALLING); // Interrupt for third sensor  
}

void loop() {
  unsigned long currentMillis = millis();

  // Check WiFi status and reconnect if necessary
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
  }

  // Read DHT11 sensor data
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // Check if any reads failed and exit early (to try again)
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println(F("Failed to read from DHT sensor!"));
    return;
  }

  // Read TDS sensor data
  static unsigned long analogSampleTimepoint = millis();
  if (millis() - analogSampleTimepoint > 40U) {  // Every 40 milliseconds, read the analog value from the ADC
    analogSampleTimepoint = millis();
    analogBuffer[analogBufferIndex] = analogRead(TdsSensorPin);    // Read the analog value and store it in the buffer
    analogBufferIndex++;
    if (analogBufferIndex == SCOUNT) {
      analogBufferIndex = 0;
    }
  }

  static unsigned long tdsCalculationTimepoint = millis();
  if (millis() - tdsCalculationTimepoint > 800U) {
    tdsCalculationTimepoint = millis();

    // Calculate the average voltage
    for (int i = 0; i < SCOUNT; i++) {
      analogBufferTemp[i] = analogBuffer[i];
    }
    averageVoltage = getMedianNum(analogBufferTemp, SCOUNT) * (float)VREF / 1024.0; // Read the analog value more stable by the median filtering algorithm

    // Voltage check and TDS calculation
    if (averageVoltage > 0.1 && averageVoltage < 4.9) { // Ensure the sensor is connected and readings are valid
      tdsValue = (133.42 * averageVoltage * averageVoltage * averageVoltage - 255.86 * averageVoltage * averageVoltage + 857.39 * averageVoltage) * 0.5; // Convert voltage value to TDS value
    } else {
      tdsValue = 0; // Set to 0 or another appropriate value if no valid reading
    }

    // Display TDS value on LCD
    lcd.setCursor(0, 1); // Set cursor to first position on the second line
    lcd.print("                "); // Clear the line
    lcd.setCursor(0, 1); // Reset cursor
    lcd.print(tdsValue, 0);
    lcd.print(" PPM");
  }

  // Calculate water flow rate for each sensor
  if ((millis() - oldTime) > 1000) {
    oldTime = millis();

    flowRate1 = (flowPulseCount1 / 7.5); // Sensor 1
    flowPulseCount1 = 0;

    flowRate2 = (flowPulseCount2 / 7.5); // Sensor 2
    flowPulseCount2 = 0;

    flowRate3 = (flowPulseCount3 / 7.5); // Sensor 3
    flowPulseCount3 = 0;
  }

  // Send data to the server at regular intervals
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // Create JSON structure
    StaticJsonDocument<200> doc;
    doc["suhu"] = temperature;
    doc["nutrisi"] = tdsValue;
    doc["debitAir1"] = flowRate1;
    doc["debitAir2"] = flowRate2;
    doc["debitAir3"] = flowRate3;

    String output;
    serializeJson(doc, output);

    // PUT request with parameters
    String contentType = "application/json";
    client.put(path, contentType, output);

    // Response status code
    int statusCode = client.responseStatusCode();
    // Response body
    String response = client.responseBody();

    Serial.print("Response: ");
    Serial.println(response);

    // Stop the HTTP client
    client.stop();
  }
}


void flowSensorISR1() {
  flowPulseCount1++;
}

void flowSensorISR2() {
  flowPulseCount2++;
}

void flowSensorISR3() {
  flowPulseCount3++;
}

int getMedianNum(int bArray[], int iFilterLen) {
  int bTab[iFilterLen];
  for (byte i = 0; i < iFilterLen; i++) {
    bTab[i] = bArray[i];
  }
  int i, j, bTemp;
  for (j = 0; j < iFilterLen - 1; j++) {
    for (i = 0; i < iFilterLen - j - 1; i++) {
      if (bTab[i] > bTab[i + 1]) {
        bTemp = bTab[i];
        bTab[i] = bTab[i + 1];
        bTab[i + 1] = bTemp;
      }
    }
  }
  if ((iFilterLen & 1) > 0) {
    bTemp = bTab[(iFilterLen - 1) / 2];
  } else {
    bTemp = (bTab[iFilterLen / 2] + bTab[iFilterLen / 2 - 1]) / 2;
  }
  return bTemp;
}

void connectToWiFi() {
  status = WL_IDLE_STATUS;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Menghubungkan");
  lcd.setCursor(0, 1);
  lcd.print("ke WiFi " + ssid_string);

  // Attempt to connect to WiFi network
  while (status != WL_CONNECTED) {
    Serial.print("Attempting to connect to Network named: ");
    Serial.println(ssid);
    status = WiFi.begin(ssid, pass);

    // Wait for connection or retry
    delay(5000); // Wait 5 seconds before retrying
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Berhasil");
  lcd.setCursor(0, 1);
  lcd.print("Terhubung!");
  delay(1000);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Nutrisi:");
  lcd.createChar(0, customChar);
  lcd.setCursor(15, 0);
  lcd.write(0);

  Serial.print("Connected to WiFi network with IP: ");
  Serial.println(WiFi.localIP());
}
