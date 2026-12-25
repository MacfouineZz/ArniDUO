#include <Arduino.h>
// Arniduo v1 - test : altitude + vitesse + acceleration/gyro (MPU6050) + orientation (quaternion) -> log.csv sur SD, et au choix :
//   env "nano"      : affichage sur le moniteur serie (115200)
//   env "nano_elrs" : telemetrie CRSF (400000 bauds) vers un RadioMaster RP1 branche sur D1
// Branchements : SD CS=D10 (MOSI D11, MISO D12, SCK D13) | BMP280 + MPU6050 (0x68) SDA=A4, SCL=A5
#include <Wire.h>
#include <SD.h>
#include <Adafruit_BMP280.h>

const uint8_t  PIN_SD_CS = 10;
const uint16_t PERIODE_MS = 100;   // 10 mesures par seconde
const uint8_t  MPU = 0x68;

Adafruit_BMP280 bmp;
File fichier;
float pression0, altPrec, vitesse;
uint32_t tPrec, uPrec;
float imu[6];                      // acceleration x y z (mg), gyro x y z (deg/s)
float gb[3], gp[3];                 // biais du gyro (mesure au demarrage, puis suivi a l'arret), gyro precedent
float q[4] = {1, 0, 0, 0};          // orientation (quaternion w x y z) : carte -> monde, monte dans n'importe quel sens

#ifdef ELRS
// Trame CRSF : 0xC8, longueur, type, n valeurs (int16), CRC8 (polynome 0xD5)
void crsf(uint8_t type, const int16_t *v, uint8_t n) {
  uint8_t f[12] = {0xC8, uint8_t(2 * n + 2), type}, c = 3 + 2 * n;
  for (uint8_t i = 0; i < n; i++) { f[3 + 2 * i] = v[i] >> 8; f[4 + 2 * i] = v[i]; }
  for (uint8_t i = 2; i < c; i++) {
    f[c] ^= f[i];
    for (uint8_t b = 0; b < 8; b++) f[c] = f[c] & 0x80 ? (f[c] << 1) ^ 0xD5 : f[c] << 1;
  }
  Serial.write(f, c + 1);
}
#endif

void mpuEcrire(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(v);
  Wire.endTransmission();
}

int16_t lire16() { int16_t v = Wire.read() << 8; return v | Wire.read(); }

void mpuLire() {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)14);
  for (uint8_t i = 0; i < 7; i++) {           // ax ay az temp gx gy gz
    int16_t v = lire16();
    if (i != 3) imu[i - (i > 3)] = v / (i < 3 ? 2.048 : 16.4);   // +-16 g -> mg, +-2000 deg/s
  }
}

// Filtre de Mahony : gyro integre, recale par l'accelerometre quand il mesure ~1 g (pas pendant la poussee).
// La rotation autour de la verticale (yaw) n'a pas de reference : elle derive lentement.
void filtre(float dt, float k) {
  float yz = sqrt(imu[1] * imu[1] + imu[2] * imu[2]), n = sqrt(imu[0] * imu[0] + yz * yz), w[3];
  bool fixe = n > 900 && n < 1200;            // immobile : 1 g et gyro qui ne bouge plus
  for (uint8_t i = 0; i < 3; i++) { fixe &= fabs(imu[3 + i] - gp[i]) < 1; gp[i] = imu[3 + i]; }
  for (uint8_t i = 0; i < 3; i++) {
    if (fixe) gb[i] += (imu[3 + i] - gb[i]) * dt * 0.5;   // le zero du gyro suit sa derive (chauffe) tant que ca ne bouge pas
    w[i] = (imu[3 + i] - gb[i]) * DEG_TO_RAD;
  }
  if (n > 800 && n < 1200) {                  // la gravite mesuree tire l'orientation estimee
    float g[3] = {2 * (q[1] * q[3] - q[0] * q[2]), 2 * (q[0] * q[1] + q[2] * q[3]), q[0] * q[0] - q[1] * q[1] - q[2] * q[2] + q[3] * q[3]};
    w[0] += k * (imu[1] * g[2] - imu[2] * g[1]) / n;
    w[1] += k * (imu[2] * g[0] - imu[0] * g[2]) / n;
    w[2] += k * (imu[0] * g[1] - imu[1] * g[0]) / n;
  }
  float p[4] = {q[0], q[1], q[2], q[3]}, l = 0;
  q[0] += 0.5 * dt * (-p[1] * w[0] - p[2] * w[1] - p[3] * w[2]);
  q[1] += 0.5 * dt * ( p[0] * w[0] + p[2] * w[2] - p[3] * w[1]);
  q[2] += 0.5 * dt * ( p[0] * w[1] - p[1] * w[2] + p[3] * w[0]);
  q[3] += 0.5 * dt * ( p[0] * w[2] + p[1] * w[1] - p[2] * w[0]);
  for (uint8_t i = 0; i < 4; i++) l += q[i] * q[i];
  l = 1 / sqrt(l);
  for (uint8_t i = 0; i < 4; i++) q[i] *= l;
}

void ecrire(uint32_t t, float temp, float pa, float alt) {
#ifdef ELRS
  static uint8_t k;                                       // orientation a chaque tour + 1 autre trame
  int16_t o[4];                                           // orientation : quaternion x 10000
  for (uint8_t i = 0; i < 4; i++) o[i] = q[i] * 10000;
  crsf(0x1E, o, 4);
  int16_t a[3] = {int16_t(alt * 10 + 10000)};             // altitude : dm + 10000
  switch (k++ % 3) {
    case 0: crsf(0x09, a, 1); break;
    case 1: a[0] = vitesse * 100; crsf(0x07, a, 1); break;   // vitesse verticale : cm/s
    default: for (uint8_t i = 0; i < 3; i++) a[i] = imu[i]; crsf(0x1F, a, 3);   // acceleration : mg
  }
#else
  Serial.print(F("temps "));    Serial.print(t);          Serial.print(F(" ms | "));
  Serial.print(F("altitude ")); Serial.print(alt, 2);     Serial.print(F(" m | "));
  Serial.print(F("vitesse "));  Serial.print(vitesse, 2); Serial.print(F(" m/s | "));
  Serial.print(F("pression ")); Serial.print(pa, 0);      Serial.print(F(" Pa | "));
  Serial.print(F("temp "));     Serial.print(temp, 1);    Serial.print(F(" C | acc"));
  for (uint8_t i = 0; i < 6; i++) {
    Serial.print(' ');
    Serial.print(imu[i], i < 3 ? 0 : 1);
    if (i == 2) Serial.print(F(" mg | gyro"));
  }
  Serial.print(F(" dps | quaternion"));
  for (uint8_t i = 0; i < 4; i++) { Serial.print(' '); Serial.print(q[i], 3); }
  Serial.println();
#endif
  fichier.print(t);       fichier.print(',');
  fichier.print(temp, 1); fichier.print(',');
  fichier.print(pa, 0);   fichier.print(',');
  fichier.print(alt, 2);  fichier.print(',');
  fichier.print(vitesse, 2);
  for (uint8_t i = 0; i < 6; i++) { fichier.print(','); fichier.print(imu[i], i < 3 ? 0 : 1); }
  for (uint8_t i = 0; i < 4; i++) { fichier.print(','); fichier.print(q[i], 4); }
  fichier.println();
  fichier.flush();
}

void arret(const __FlashStringHelper *msg) {
  Serial.println(msg);
  while (1);
}

void setup() {
#ifdef ELRS
  Serial.begin(400000);
#else
  Serial.begin(115200);
#endif
  if (!bmp.begin(0x76)) arret(F("BMP280 introuvable (essaie 0x77)"));
  Wire.beginTransmission(MPU);
  if (Wire.endTransmission()) arret(F("MPU6050 introuvable (essaie 0x69)"));
  Wire.setClock(400000);
  mpuEcrire(0x6B, 0);                         // sortie de veille
  mpuEcrire(0x1A, 3);                         // filtre passe-bas 44 Hz (vibrations du moteur)
  mpuEcrire(0x1C, 0x18);                      // acceleration +-16 g
  mpuEcrire(0x1B, 0x18);                      // gyro +-2000 deg/s
  if (!SD.begin(PIN_SD_CS)) arret(F("Carte SD introuvable (FAT32 ?)"));
  fichier = SD.open("log.csv", FILE_WRITE);
  if (!fichier) arret(F("Impossible d'ouvrir log.csv"));
  if (!fichier.size()) fichier.println(F("temps_ms,temp_C,pression_Pa,altitude_m,vitesse_ms,ax_mg,ay_mg,az_mg,gx_dps,gy_dps,gz_dps,qw,qx,qy,qz"));

  for (uint8_t i = 0; i < 20; i++) {          // pression au sol = altitude 0
    pression0 += bmp.readPressure() / 100.0 / 20;
    mpuLire();
    for (uint8_t j = 0; j < 3; j++) gb[j] += imu[3 + j] / 20;
    delay(50);
  }
  for (uint8_t i = 0; i < 100; i++) filtre(0.01, 10);   // orientation initiale : se cale vite sur la gravite
  tPrec = millis();
  uPrec = micros();
}

void loop() {
  uint32_t u = micros();                      // gyro/orientation en continu, journal/envoi a 10 Hz
  float dt = (u - uPrec) * 1e-6;
  uPrec = u;
  mpuLire();
  filtre(dt, 2);                              // 2 = vitesse de recalage sur la gravite (1/s)
  if (millis() - tPrec < PERIODE_MS) return;
  uint32_t t = millis();
  float pa  = bmp.readPressure();
  float alt = bmp.readAltitude(pression0);
  vitesse += 0.3 * ((alt - altPrec) * 1000.0 / (t - tPrec) - vitesse);   // filtre
  altPrec = alt;
  tPrec = t;

  ecrire(t, bmp.readTemperature(), pa, alt);
}
