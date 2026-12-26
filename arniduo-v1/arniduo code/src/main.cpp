// Arniduo v1 : l'ordinateur de bord de la fusee.
// Servo sur D5, LED du Nano (L), mesures enregistrees dans vol.csv sur la carte SD.
// Tout ce qui est apres // est un commentaire : l'Arduino ne le lit pas.
//
// Un programme Arduino a toujours deux parties :
//   setup() : fait UNE fois a l'allumage
//   loop()  : recommence sans arret, des milliers de fois
// Chaque instruction finit par ";" et les { } entourent un bloc d'instructions.

// ---- Les bibliotheques : du code deja ecrit par d'autres ----
#include <Wire.h>             // I2C : parler aux capteurs (fils A4 et A5)
#include <SD.h>               // la carte SD
#include <Servo.h>            // le servomoteur
#include <Adafruit_BMP280.h>  // le capteur de pression (donne l'altitude)
#include "apogee.h"           // notre fichier qui decide d'ejecter

// ===================== LES REGLAGES (tu peux les changer) =====================
// "const int" = un nombre entier qui ne change jamais pendant le programme.
// Servo 360 degres : le nombre regle la VITESSE et le sens, pas l'angle.
const int DEGRE_OUVERT = 0;    // a l'ejection : 0 = a fond, 180 = a fond dans l'autre sens
const int DUREE_SERVO = 2000;  // temps de rotation en millisecondes (2000 = 2 s)

// ---- Les branchements (a changer si tu ressoudes ailleurs) ----
const int LED = 13;            // la LED "L" du Nano (D13, partagee avec la carte SD)
const int CLE = 2;             // D2 : interrupteur a cle vers GND (ferme = arme)
const int PIN_SERVO = 5;       // D5 : fil signal du servo
const int MPU = 0x68;          // adresse I2C du MPU6050 (accelerometre + gyro)

// ===================== LES OBJETS ET LES VARIABLES =====================
Adafruit_BMP280 bmp;           // le capteur d'altitude, on l'appelle "bmp"
File carte;                    // le fichier sur la carte SD
Servo servo;                   // le servomoteur

// Une variable = une case avec un nom, qui garde une valeur.
// "float" = un nombre a virgule.
float ax, ay, az;              // acceleration sur les 3 axes, en g
float gx, gy, gz;              // vitesse de rotation, en degres par seconde
float zeroX, zeroY, zeroZ;     // petite erreur du gyro au repos (on l'enleve)
float x, y, z;                 // ou est le haut, vu par la carte (fleche de longueur 1)
float x0, y0, z0;              // le haut au depart = la direction du nez
float pressionSol;             // pression au sol = altitude 0
float vitesse, altAvant;       // vitesse en m/s, et altitude de la mesure d'avant
unsigned long avant;           // heure du tour precedent (microsecondes)
unsigned long derniereMesure;  // heure de la derniere mesure (millisecondes)
bool armee = false;            // true quand la cle est tournee
unsigned long heureEjection;   // heure de l'ejection (0 = pas encore)

// ===================== LES PETITES FONCTIONS =====================
// "void" = la fonction fait quelque chose mais ne repond rien.

// Ecrit un reglage dans la memoire du MPU6050 (ne pas toucher)
void regler(int registre, int valeur) {
  Wire.beginTransmission(MPU);   // "allo MPU"
  Wire.write(registre);          // quelle case
  Wire.write(valeur);            // quoi mettre dedans
  Wire.endTransmission();        // "au revoir"
}

// Lit un nombre envoye par le MPU. Il arrive en deux morceaux qu'on recolle.
float lire() {
  int haute = Wire.read();
  int basse = Wire.read();
  return (int16_t)(haute << 8 | basse);
}

// Demande au MPU toutes ses mesures
void lireMPU() {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);              // la case ou commencent les mesures
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, 14);     // "envoie-moi 14 morceaux"
  // on divise pour passer des chiffres du capteur a des vraies unites
  ax = lire() / 2048;  ay = lire() / 2048;  az = lire() / 2048;
  lire();                        // temperature, pas utilisee
  gx = lire() / 16.4;  gy = lire() / 16.4;  gz = lire() / 16.4;
}

// Affiche un message sur l'ordinateur ET l'ecrit sur la carte SD
void dire(const char *message) {
  Serial.println(message);
  carte.println(message);
}

// ===================== SETUP : une fois a l'allumage =====================
void setup() {
  pinMode(CLE, INPUT_PULLUP);    // D2 lit LOW quand la cle la relie a GND
  pinMode(LED, OUTPUT);          // D3 est une sortie (elle envoie du courant)
  pinMode(PIN_SERVO, OUTPUT);    // pas de signal sur D5 = servo immobile
  Serial.begin(115200);          // liaison avec l'ordinateur (vitesse du moniteur)
  Wire.begin();                  // demarrer l'I2C
  Wire.setWireTimeout(3000, true);     // ne pas rester bloque si un fil bouge
  // "!" veut dire NON. Si un appareil ne repond pas, on s'arrete la (while true)
  if (!bmp.begin(0x76)) { Serial.println("ERREUR BMP280"); while (true); }
  if (!SD.begin(10))    { Serial.println("ERREUR carte SD"); while (true); }   // 10 = pin D10
  regler(0x6B, 0);               // reveiller le MPU
  regler(0x1C, 0x18);            // mesurer jusqu'a 16 g
  regler(0x1B, 0x18);            // mesurer jusqu'a 2000 degres par seconde
  carte = SD.open("vol.csv", FILE_WRITE);   // ouvrir le fichier (ajoute a la fin)
  delay(500);                    // attendre 500 ms

  // "for" repete : ici 100 fois. NE PAS BOUGER la carte pendant ce temps.
  for (int i = 0; i < 100; i++) {
    lireMPU();
    zeroX += gx / 100;  zeroY += gy / 100;  zeroZ += gz / 100;   // moyenne
    delay(10);
  }
  // On retient ou est le haut au depart (sqrt = racine carree)
  float g = sqrt(ax * ax + ay * ay + az * az);
  x = x0 = ax / g;  y = y0 = ay / g;  z = z0 = az / g;
  pressionSol = bmp.readPressure() / 100;   // ici = altitude 0

  dire("temps,altitude,g,inclinaison,phase");   // titres des colonnes du fichier
  dire("PRET");
  avant = micros();              // micros() = heure en millioniemes de seconde
}

// ===================== LOOP : recommence sans arret =====================
void loop() {
  SPCR &= ~_BV(SPE);   // prete D13 a la LED ; la carte SD la reprend toute seule
  // ---- La LED donne l'etat (millis() / 100 % 2 = change toutes les 100 ms) ----
  if (!armee)                                 digitalWrite(LED, millis() % 2000 < 50); // pas armee : petit eclair
  else if (phase == SOL)                      digitalWrite(LED, millis() / 100 % 2);  // armee : tres rapide
  else if (phase == VOL || phase == FENETRE)  digitalWrite(LED, HIGH);                // en vol : fixe
  else                                        digitalWrite(LED, millis() / 500 % 2);  // ejecte : lent

  // ---- A. Suivre la rotation de la fusee (le plus souvent possible) ----
  lireMPU();
  float dt = (micros() - avant) / 1000000.0;    // secondes depuis le dernier tour
  avant = micros();
  float rx = (gx - zeroX) * DEG_TO_RAD * dt;    // petite rotation depuis le dernier tour
  float ry = (gy - zeroY) * DEG_TO_RAD * dt;
  float rz = (gz - zeroZ) * DEG_TO_RAD * dt;
  // maths : on fait tourner la fleche "haut" comme la carte a tourne (ne pas toucher)
  float nx = x + rz * y - ry * z;
  float ny = y + rx * z - rz * x;
  float nz = z + ry * x - rx * y;
  float longueur = sqrt(nx * nx + ny * ny + nz * nz);
  x = nx / longueur;  y = ny / longueur;  z = nz / longueur;

  // ---- B. La suite seulement toutes les 100 ms (10 fois par seconde) ----
  unsigned long temps = millis();               // millis() = heure en millisecondes
  if (temps - derniereMesure < 100) return;     // pas encore l'heure : on repart
  derniereMesure = temps;

  // ---- La cle : elle ne compte qu'au sol (en vol on reste arme) ----
  bool cle = digitalRead(CLE) == LOW;
  if (phase == SOL && cle != armee) {
    armee = cle;
    secousse = 0;                               // on oublie les secousses d'avant
    if (armee) {                                // on refait le zero : FUSEE DEBOUT !
      float force = sqrt(ax * ax + ay * ay + az * az);
      x = x0 = ax / force;  y = y0 = ay / force;  z = z0 = az / force;
      pressionSol = bmp.readPressure() / 100;
      altAvant = 0;  vitesse = 0;
      dire("ARMEE");
    } else dire("DESARMEE");
  }

  // ---- C. Les mesures ----
  float alt = bmp.readAltitude(pressionSol);    // altitude en metres
  // metres en 0,1 s x 10 = metres par seconde. Le 0.3 lisse les tremblements.
  vitesse += 0.3 * ((alt - altAvant) * 10 - vitesse);
  altAvant = alt;
  float g = sqrt(ax * ax + ay * ay + az * az);  // force totale ressentie
  // angle entre le haut actuel et le haut du depart : 0 = debout, 90 = couche
  float penche = acos(constrain(x * x0 + y * y0 + z * z0, -1, 1)) * RAD_TO_DEG;

  // ---- D. Arreter le servo apres DUREE_SERVO ----
  if (heureEjection > 0 && temps - heureEjection > DUREE_SERVO) servo.detach();   // coupe le signal

  // ---- E. Demander a apogee.h s'il faut ejecter ----
  int ancienne = phase;                         // on garde la phase d'avant
  if (armee && ejecter(temps, alt, g, penche)) {   // jamais sans la cle
    servo.attach(PIN_SERVO);                    // on envoie le signal sur D5
    servo.write(DEGRE_OUVERT);                  // le servo tourne
    heureEjection = temps;
  }
  if (phase != ancienne) {                      // "!=" veut dire "different de"
    if (phase == VOL)     dire("DECOLLAGE");
    if (phase == FENETRE) dire("FENETRE OUVERTE");
    if (phase == EJECTE)  dire("EJECTION apogee");
    if (phase == FORCE)   dire("EJECTION FORCEE");
  }

  // ---- F. Afficher sur le moniteur serie ----
  // print = ecrire a la suite, println = ecrire puis aller a la ligne
  Serial.print("altitude ");       Serial.print(alt);
  Serial.print(" m | vitesse ");   Serial.print(vitesse);
  Serial.print(" m/s | inclinaison "); Serial.println(penche, 0);   // 0 chiffre apres la virgule

  // ---- G. Enregistrer sur la carte SD (virgules = colonnes d'un tableau) ----
  carte.print(temps);  carte.print(',');
  carte.print(alt);    carte.print(',');
  carte.print(g);      carte.print(',');
  carte.print(penche); carte.print(',');
  carte.println(phase);
  carte.flush();                                // sauvegarder tout de suite
}
