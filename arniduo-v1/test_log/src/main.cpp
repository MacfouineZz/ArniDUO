#include <Arduino.h>
// Arniduo v1 - test : altitude + vitesse -> moniteur serie (115200) et log.csv sur SD
// Branchements : SD CS=D10 (MOSI D11, MISO D12, SCK D13) | BMP280 SDA=A4, SCL=A5
#include <SD.h>
#include <Adafruit_BMP280.h>

const uint8_t  PIN_SD_CS = 10;
const uint16_t PERIODE_MS = 100;   // 10 mesures par seconde

Adafruit_BMP280 bmp;
File fichier;
float pression0, altPrec, vitesse;
uint32_t tPrec;

void ecrire(uint32_t t, float temp, float pa, float alt) {
  Serial.print(F("temps ")); Serial.print(t);       Serial.print(F(" ms | "));
  Serial.print(F("altitude ")); Serial.print(alt, 2); Serial.print(F(" m | "));
  Serial.print(F("vitesse ")); Serial.print(vitesse, 2); Serial.print(F(" m/s | "));
  Serial.print(F("pression ")); Serial.print(pa, 0);  Serial.print(F(" Pa | "));
  Serial.print(F("temp ")); Serial.print(temp, 1);    Serial.println(F(" C"));

  fichier.print(t);       fichier.print(',');
  fichier.print(temp, 1); fichier.print(',');
  fichier.print(pa, 0);   fichier.print(',');
  fichier.print(alt, 2);  fichier.print(',');
  fichier.println(vitesse, 2);
  fichier.flush();
}

void arret(const __FlashStringHelper *msg) {
  Serial.println(msg);
  while (1);
}

void setup() {
  Serial.begin(115200);
  if (!bmp.begin(0x76)) arret(F("BMP280 introuvable (essaie 0x77)"));
  if (!SD.begin(PIN_SD_CS)) arret(F("Carte SD introuvable (FAT32 ?)"));
  fichier = SD.open("log.csv", FILE_WRITE);
  if (!fichier) arret(F("Impossible d'ouvrir log.csv"));
  if (!fichier.size()) fichier.println(F("temps_ms,temp_C,pression_Pa,altitude_m,vitesse_ms"));

  for (uint8_t i = 0; i < 20; i++) {          // pression au sol = altitude 0
    pression0 += bmp.readPressure() / 100.0 / 20;
    delay(50);
  }
  tPrec = millis();
}

void loop() {
  while (millis() - tPrec < PERIODE_MS);
  uint32_t t = millis();
  float pa  = bmp.readPressure();
  float alt = bmp.readAltitude(pression0);
  vitesse += 0.3 * ((alt - altPrec) * 1000.0 / (t - tPrec) - vitesse);   // filtre
  altPrec = alt;
  tPrec = t;

  ecrire(t, bmp.readTemperature(), pa, alt);
}
