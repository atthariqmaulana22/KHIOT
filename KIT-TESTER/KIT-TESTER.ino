// BUAT ARDUINO -- LED, LCD, Potensio, Buzzer
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>

// #define LED_PIN 9    
// #define POT_PIN A0   

// LiquidCrystal_I2C lcd(0x27, 16, 2); 

// void setup() {
//   pinMode(LED_PIN, OUTPUT);
//   lcd.begin(16, 2);
//   lcd.backlight();
//   lcd.setCursor(0, 0);
//   lcd.print("Kecerahan:");
// }

// void loop() {
//   int potValue = analogRead(POT_PIN);  
//   int ledBrightness = map(potValue, 0, 1023, 0, 255); 
//   analogWrite(LED_PIN, ledBrightness);  

//   lcd.setCursor(0, 1);
//   lcd.setCursor(11, 1);
//   lcd.print(ledBrightness);

//   delay(200);
// }

//                              KEYPAD

// #include <Keypad.h>

// const byte ROWS = 4; 
// const byte COLS = 3; 

// char keys[ROWS][COLS] = {
//   {'1', '2', '3'},
//   {'4', '5', '6'},
//   {'7', '8', '9'},
//   {'*', '0', '#'}
// };

// byte rowPins[ROWS] = {9, 8, 7, 6};
// byte colPins[COLS] = {5, 4, 3};   

// Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// void setup() {
//   Serial.begin(9600);
//   Serial.println("Masukkan angka dari keypad");
// }

// void loop() {
//   char key = keypad.getKey(); 

//   if (key) { 
//     Serial.print("Input: ");
//     Serial.println(key);
//   }
// }


//                             PING + PIR

#define PIR_PIN 7
#define TRIG_PIN 9
#define ECHO_PIN 10

int mode = 0; 
void setup() {
  Serial.begin(9600);
  pinMode(PIR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Serial.println("Masukkan perintah:");
  Serial.println("1 - Aktifkan Sensor PING");
  Serial.println("2 - Aktifkan Sensor PIR");
  Serial.println("0 - Berhenti");
}

void loop() {
  if (Serial.available()) {
    char input = Serial.read();
    
    if (input == '0' || input == '1' || input == '2') {
      mode = input - '0'; 
      Serial.print("Mode diubah ke: ");
      Serial.println(mode);
    }
  }

  switch (mode) {
    case 1:
      bacaUltrasonik();
      break;
    case 2:
      bacaPIR();
      break;
    case 0:
      Serial.println("Sensor dimatikan...");
      delay(1000);
      break;
  }
}

void bacaUltrasonik() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH);
  float distance = duration * 0.034 / 2; 

  Serial.print("Jarak: ");
  Serial.print(distance);
  Serial.println(" cm");

  delay(500);
}

void bacaPIR() {
  int motion = digitalRead(PIR_PIN);

  if (motion == HIGH) {
    Serial.println("Sensornya bisa!");
  } else {
    Serial.println("Tidak ada gerakan.");
  }

  delay(500);
}