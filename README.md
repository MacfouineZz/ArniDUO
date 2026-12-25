# Arniduo

Ordinateur de bord de fusée sur plaque d'essai (sans PCB) : Arduino Nano, module carte SD, BMP280, MPU6050 (accéléromètre/gyro) et un MOSFET pour commander une charge 7,4 V.

*English: flight computer for a model rocket on a perfboard — Arduino Nano, SD module, BMP280, MPU6050 and a MOSFET output. Logs altitude, speed and IMU data to serial and `log.csv`.*

## Avancement

- [x] Schéma de câblage (`arniduo-v1/schema.html`)
- [x] Test altitude + vitesse sur moniteur série et `log.csv` (SD)
- [x] Télémétrie ELRS descendante (altitude + vitesse, code compilé, **pas encore testé en vrai**)
- [x] MPU6050 : accélération (mg) et gyro (°/s) dans `log.csv` et sur le moniteur (compilé, **pas encore testé en vrai**)
- [ ] Test du MOSFET (en attente de la pièce)
- [ ] Détection de l'apogée
- [ ] Déclenchement de la charge

## Contenu

| Dossier | Rôle |
|---|---|
| `arniduo-v1/schema.html`, `schema.svg` | Schéma et tableaux de branchement |
| `arniduo-v1/test_log/` | Projet PlatformIO de test (Nano, BMP280, MPU6050, SD) |

## Utilisation

1. Ouvrir `arniduo-v1/test_log/` dans VS Code avec PlatformIO.
2. Env `nano` : Upload, puis moniteur série à 115200.
3. Env `nano_elrs` : télémétrie CRSF à 400000 bauds vers un RadioMaster RP1 sur D1 (voir `schema.html`). Plus de moniteur série ; débrancher D1 pour téléverser. Le RP1 reçoit les trames sur son pad RX (TX libre) ; même version ELRS et même phrase d'association que le TX au sol ; affichage avec `site_telemetrie.py` du projet télémétrie ELRS.

## Sécurité

La sortie MOSFET peut commander un allumeur : interrupteur d'armement, pull-down 100 kΩ sur la grille, allumeur branché en dernier, test avec une LED d'abord.
