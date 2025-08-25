
#include "DHT.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define DHTPIN D5         // Digital pin connected to the DHT sensor
#define DHTTYPE DHT21    // DHT 21 (AM2301)

DHT dht(DHTPIN, DHTTYPE);

// Alamat I2C dan ukuran LCD (16x2)
LiquidCrystal_I2C lcd(0x27, 16, 2); 

void setup() {
  lcd.init();                      // initialize the lcd 
  // Print a message to the LCD.
  lcd.backlight();
  dht.begin();
  // lcd.setCursor(3,0);
  // lcd.print("Hello, world!");
  // lcd.setCursor(2,1);
  // lcd.print("Ywrobot Arduino!");
  //  lcd.setCursor(0,2);
  // lcd.print("Arduino LCM IIC 2004");
  //  lcd.setCursor(2,3);
  // lcd.print("Power By Ec-yuan!");
}

void loop() {
  // Read DHT21 sensor data
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // Check if any reads failed and exit early (to try again)
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println(F("Failed to read from DHT sensor!"));
    return;
  }

  // Display temperature and humidity on LCD
  lcd.setCursor(0, 1); // Set cursor to first position on the second line
  lcd.print("                "); // Clear the line
  lcd.setCursor(0, 1); // Reset cursor
  lcd.print("Suhu: ");
  lcd.print(temperature, 1);
  lcd.print(" C");

  lcd.setCursor(0, 0); // Set cursor to first position on the first line
  lcd.print("Humid.: ");
  lcd.print(humidity, 1);
  lcd.print(" %");

  delay(2000); // Delay to reduce screen flicker and give a readable update interval
}