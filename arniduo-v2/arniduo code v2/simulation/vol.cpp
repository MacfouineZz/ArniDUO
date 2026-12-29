// Vol simule (montee droite 1D, bruit des capteurs) : regle la fenetre de detection de apogee.h
// g++ -O2 -o vol vol.cpp && ./vol [masse_kg] [poussee_N] [duree_s] [diametre_m]     (defauts : 0.5 40 1.5 0.029)
// Il lance 200 vols avec des ecarts (poussee +-15 %, masse +-10 %, trainee +-30 %), en deduit la fenetre,
// puis verifie que le detecteur trouve l'apogee dans la fenetre pour tous les vols.
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <random>
#include <algorithm>
#include "../src/apogee.h"

struct Vol { float tApo, hApo, tDet, hDet; };

// graine 0 = vol nominal ; ouvre/ferme = fenetre testee ; penche = la fusee bascule apres l'apogee (sinon reste droite)
Vol vol(int graine, float m, float F, float tb, float d, float ouvre, float ferme, bool penche) {
  std::mt19937 g(graine);
  auto ecart = [&](float a) { return graine ? std::uniform_real_distribution<float>(1 - a, 1 + a)(g) : 1.f; };
  std::normal_distribution<float> bruit(0, 1);
  m *= ecart(.1); F *= ecart(.15);
  float cx = 3.14159f * d * d / 4 * 0.5f * ecart(.3);      // Cd x surface
  phase = SOL; compte = 0; altMax = 0; secousse = depart = 0;
  ::ouvre = ouvre; ::ferme = ferme;
  Vol r = {0, 0, 0, 0};
  float h = 0, v = 0;
  for (int i = -500; i < 6000; i++) {                       // pas de 10 ms, 5 s au sol avant le depart
    float t = i * 0.01f, trainee = 0.6f * cx * v * fabs(v), pousse = (t >= 0 && t < tb) ? F : 0;
    float a = (pousse - trainee) / m;                       // ce que mesure l'accelerometre (m/s2)
    if (t < 0 || (h <= 0 && a < 9.81f)) a = 9.81f; else { v += (a - 9.81f) * 0.01f; h += v * 0.01f; }
    if (t > 0 && h <= 0) break;                             // atterri
    if (!r.tApo && t > 0 && v <= 0) { r.tApo = t; r.hApo = h; }
    if (i % 10) continue;                                   // mesure a 10 Hz
    float alt = h + 0.25f * bruit(g);
    float incl = (penche && r.tApo) ? std::min(150.f, 3 + 30 * (t - r.tApo)) : 3;
    if (ejecter((t + 5) * 1000, alt, fabs(a) / 9.81f * 1.08f + 0.03f * bruit(g), incl) && !r.tDet) { r.tDet = phase == EJECTE ? t : 0; r.hDet = h; }
  }
  return r;
}

int main(int argc, char **argv) {
  float p[4] = {0.5, 40, 1.5, 0.029};
  for (int i = 1; i < argc && i < 5; i++) p[i - 1] = atof(argv[i]);
  Vol n = vol(0, p[0], p[1], p[2], p[3], 0, 999, true);
  printf("Vol nominal : apogee %.0f m a %.1f s apres le decollage\n", n.hApo, n.tApo);
  float tMin = 1e9, tMax = 0;
  for (int i = 1; i <= 200; i++) { Vol r = vol(i, p[0], p[1], p[2], p[3], 0, 999, true); tMin = std::min(tMin, r.tApo); tMax = std::max(tMax, r.tApo); }
  float ouvre = floor(0.8f * tMin * 2) / 2, ferme = ceil(1.3f * tMax * 2) / 2;
  printf("200 vols avec ecarts : apogee entre %.1f s et %.1f s\n", tMin, tMax);
  printf("Fenetre conseillee : de %.1f s a %.1f s (80 %% du plus tot, 130 %% du plus tard)\n", ouvre, ferme);
  for (int penche = 1; penche >= 0; penche--) {
    int ok = 0; float retard = 0, perte = 0;
    for (int i = 1; i <= 200; i++) {
      Vol r = vol(i, p[0], p[1], p[2], p[3], ouvre, ferme, penche);
      if (r.tDet && r.tDet >= ouvre && r.tDet <= ferme) { ok++; retard = std::max(retard, r.tDet - r.tApo); perte = std::max(perte, r.hApo - r.hDet); }
    }
    printf("%s : apogee trouve dans la fenetre %d/200, pire retard %.1f s (%.1f m sous l'apogee)\n",
           penche ? "fusee qui bascule apres l'apogee" : "fusee qui reste droite              ", ok, retard, perte);
  }
  printf("A mettre dans apogee.h : float ouvre = %.1f, ferme = %.1f;\n", ouvre, ferme);
}
