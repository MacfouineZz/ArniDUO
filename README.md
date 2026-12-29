# Arniduo

Ordinateur de bord de fusée sur plaque d'essai (sans PCB) : Arduino Nano, module carte SD, BMP280, MPU6050, servomoteur (D5) et interrupteur à clé d'armement (D2). La LED « L » du Nano donne l'état.

*English: flight computer for a model rocket on a perfboard — Arduino Nano, SD module, BMP280, MPU6050, a deployment servo and a key arming switch; the onboard LED shows the state. Detects liftoff and apogee, logs to `vol.csv`.*

## Fonctionnement

0. Clé tournée au sol (fusée debout et immobile) : arme et refait le zéro. Sans clé, aucune éjection ; la clé est ignorée en vol.
1. Décollage : secousse puis altitude qui monte.
2. Fenêtre d'éjection (3 à 6,5 s en vol, 2 à 20 s en test) : éjecte si le nez passe sous l'horizontale, ou si la fusée redescend presque en chute libre.
3. Sinon, éjection forcée à la fin de la fenêtre.
4. Éjection : le servo (360°) tourne 50 ms (v2 ; 2 s en v1).

| LED « L » | État |
|---|---|
| éteinte | erreur au démarrage |
| petit éclair toutes les 2 s | désarmé |
| clignote très vite | armé, prêt |
| fixe | en vol |
| clignote lentement | éjecté |

## Avancement

- [x] Schéma de câblage (`arniduo-v1/schema.html`, sans le servo)
- [x] Altitude, vitesse et inclinaison sur le moniteur série, enregistrement dans `vol.csv`
- [x] Détection du décollage et de l'apogée (essais à la main en cours)
- [ ] Test du servo en vrai
- [ ] Réglage de la fenêtre avec le vrai moteur et la vraie masse
- [ ] MOSFET (plus tard)
- [ ] Télémétrie ELRS : retirée (RP1 grillé), ancien code dans l'historique git (`896156a`)

## Contenu

| Dossier | Rôle |
|---|---|
| `arniduo-v1/schema.html`, `schema.svg` | Schéma et tableaux de branchement |
| `arniduo-v2/arniduo code v2/` | **Code actuel** (servo 50 ms, fenêtre 3 à 6,5 s) |
| `bloc moteur/`, `bloc ordi/` | STL de la fusée, une version par dossier (à imprimer : moteur v3, ordi v5) |
| `arniduo-v1/arniduo code/` | Ancien code (PlatformIO : Nano, BMP280, MPU6050, SD, apogée) ; `simulation/vol.cpp` règle la fenêtre |

## Utilisation

1. Ouvrir `arniduo-v2/arniduo code v2/` dans VS Code avec PlatformIO.
2. Envoyer l'environnement `banc` (test à la main) ou `nano` (vol), puis moniteur série à 115200.
3. Laisser la carte debout et immobile jusqu'à `PRET`.

Branchements du servo : signal sur D5, rouge sur 5V, noir sur GND (condensateur 470 µF conseillé). Clé : entre D2 et GND.

## Sécurité

Code pas encore validé en vol. Tester au sol avec l'environnement `banc`, et ne jamais compter dessus comme seul système de récupération.
