// LE CERVEAU : ce fichier decide QUAND ouvrir le parachute.
// Tout ce qui est apres // est un commentaire : l'Arduino ne le lit pas.
#pragma once          // "ne lis ce fichier qu'une seule fois"

// ===================== LES REGLAGES (tu peux les changer) =====================
// Il y en a deux series : une pour tester a la main (banc), une pour voler (nano).
#ifdef BANC                 // si on a choisi "banc" : test a la main
// ouvre / ferme : debut et fin de la FENETRE, en secondes apres le decollage.
// Avant "ouvre" on n'ejecte jamais. A "ferme" on ejecte de force.
float ouvre = 2, ferme = 20;
// G_DEPART : secousse qui compte comme un depart (1 = pose sur la table)
// M_DEPART : hauteur a depasser pour confirmer le decollage, en metres
// M_CHUTE  : de combien il faut redescendre pour dire "on tombe", en metres
const float G_DEPART = 1.4, M_DEPART = 0.2, M_CHUTE = 0.5;
#else                       // sinon : vrai vol (valeurs plus grandes)
float ouvre = 3, ferme = 6.5; // a changer avec la simulation
const float G_DEPART = 2.5, M_DEPART = 2, M_CHUTE = 2;
#endif

// ===================== LA MEMOIRE DU VOL (ne pas toucher) =====================
// enum donne un nom a des numeros : SOL=0, VOL=1, FENETRE=2, EJECTE=3, FORCE=4
enum { SOL, VOL, FENETRE, EJECTE, FORCE };
int phase = SOL;                // ou on en est dans le vol
int compte = 0;                 // nombre de mesures de suite qui disent "apogee"
float altMax = 0;               // altitude la plus haute vue
// "unsigned long" = grand nombre entier positif, utilise pour le temps
unsigned long secousse = 0;     // heure de la derniere secousse (millisecondes)
unsigned long depart = 0;       // heure du decollage (millisecondes)

// ===================== LA DECISION =====================
// Une fonction = une recette. main.cpp l'appelle 10 fois par seconde avec :
//   temps  : millisecondes depuis l'allumage
//   alt    : altitude en metres
//   g      : acceleration (1 = pose)
//   penche : inclinaison en degres
// "bool" veut dire qu'elle repond true (ejecte !) ou false (pas maintenant).
// "return" donne la reponse ET arrete la fonction tout de suite.
bool ejecter(unsigned long temps, float alt, float g, float penche) {

  // ---- 1. Au sol : on attend le decollage ----
  if (phase == SOL) {                       // "==" veut dire "est egal a ?"
    if (g > G_DEPART) secousse = temps;     // on note l'heure de la secousse
    // "&&" veut dire ET. Il faut : une secousse, il y a moins de 1 s, et on a monte
    if (secousse > 0 && temps - secousse < 1000 && alt > M_DEPART) {
      phase = VOL;
      depart = temps;                       // le chrono du vol commence ici
    }
    return false;
  }

  // ---- 2. Deja ejecte : on ne fait plus rien ----
  if (phase == EJECTE || phase == FORCE) return false;      // "||" veut dire OU

  // ---- 3. En vol : on retient le plus haut et on regarde le chrono ----
  if (alt > altMax) altMax = alt;
  float duree = (temps - depart) / 1000.0;  // secondes depuis le decollage
  if (duree < ouvre) return false;          // trop tot
  if (duree >= ferme) {                     // trop tard : on ejecte de force
    phase = FORCE;
    return true;
  }
  phase = FENETRE;

  // ---- 4. Dans la fenetre : est-ce l'apogee ? ----
  bool descend = alt < altMax - M_CHUTE;    // vrai si on est redescendu
  bool nezEnBas = penche > 90;              // vrai si l'horizontale est depassee
  // apogee si : nez en bas, OU (on descend ET on ne sent presque plus de poids)
  if (nezEnBas || (descend && g < 0.5)) compte++;           // "++" ajoute 1
  else compte = 0;                          // sinon on recommence a zero
  if (compte < 3) return false;             // il faut 3 mesures de suite (0,3 s)
  phase = EJECTE;
  return true;                              // EJECTION !
}
