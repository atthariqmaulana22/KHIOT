#include <PZEM004Tv30.h>
#define TARIF_LISTRIK 1500   
#define PPN 0.11             

PZEM004Tv30 pzem(Serial2); 

void setup() {
    Serial.begin(115200);
}

void loop() {
    float voltage = pzem.voltage();  // (Volt)
    float current = pzem.current();  // (Ampere)
    float power = pzem.power();      // (Watt)
    float energy = pzem.energy();    // (kWh)

    // Hitung biaya listrik
    float biayaSebelumPPN = energy * TARIF_LISTRIK;
    float biayaPPN = biayaSebelumPPN * PPN;
    float totalBiaya = biayaSebelumPPN + biayaPPN;

    // Serial Monitor
    Serial.println("=== Monitoring Listrik ===");
    Serial.print("Tegangan  : "); Serial.print(voltage); Serial.println(" V");
    Serial.print("Arus      : "); Serial.print(current); Serial.println(" A");
    Serial.print("Daya      : "); Serial.print(power); Serial.println(" W");
    Serial.print("Energi    : "); Serial.print(energy); Serial.println(" kWh");
    Serial.print("Biaya PLN : Rp "); Serial.print(totalBiaya, 2); Serial.println();
    Serial.println("==========================");

    delay(2000); 
}
