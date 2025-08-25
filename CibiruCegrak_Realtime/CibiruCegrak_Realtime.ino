#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <time.h> 


const int RELAY_PIN = D5;  
bool relayActive = false;
unsigned long relayStartMillis = 0;
const unsigned long relayDuration = 5 * 60 * 1000;
const long gmtOffset_sec = 7 * 3600;
const int daylightOffset_sec = 0;

void printLocalTime(struct tm timeinfo) {
  Serial.printf("%02d:%02d:%02d %02d/%02d/%04d\n",
                timeinfo.tm_hour,
                timeinfo.tm_min,
                timeinfo.tm_sec,
                timeinfo.tm_mday,
                timeinfo.tm_mon + 1,
                timeinfo.tm_year + 1900);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);  
  WiFiManager wifiManager;

  // // Uncomment jika ingin reset WiFi
  // wifiManager.resetSettings();

  if (!wifiManager.autoConnect("CCP", "12345678")) {
    Serial.println("Gagal konek WiFi. Restart...");
    ESP.restart();
    delay(5000);
  }

  
  Serial.println("Tersambung ke WiFi!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.nist.gov");

  Serial.println("Menunggu sinkronisasi waktu...");
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWaktu tersinkronisasi!");
  printLocalTime(timeinfo);
}

void loop() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    printLocalTime(timeinfo);

    if ((timeinfo.tm_hour == 7 && timeinfo.tm_min == 0 && !relayActive) || (timeinfo.tm_hour == 17 && timeinfo.tm_min == 0 && !relayActive)) {
      relayActive = true;
      relayStartMillis = millis();
      digitalWrite(RELAY_PIN, HIGH);  
      Serial.println("Relay ON (jadwal)");
    }

    if (relayActive && millis() - relayStartMillis >= relayDuration) {
      relayActive = false;
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("Relay OFF (selesai jadwal)");
    }
  }

   // Kontrol manual dari Serial Monitor
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim(); // Hapus spasi/enter

    if (command.equalsIgnoreCase("ON")) {
      digitalWrite(RELAY_PIN, HIGH);
      relayActive = false; // hentikan mode jadwal
      Serial.println("Relay ON (manual)");
    }
    else if (command.equalsIgnoreCase("OFF")) {
      digitalWrite(RELAY_PIN, LOW);
      relayActive = false;
      Serial.println("Relay OFF (manual)");
    }
    else {
      Serial.println("Perintah tidak dikenal. Gunakan 'ON' atau 'OFF'.");
    }
  }

  delay(500);  
}
