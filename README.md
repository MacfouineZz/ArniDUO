# Arniduo

Ordinateur de bord de fusée sur plaque d'essai (sans PCB) : Arduino Nano, module carte SD, BMP280 et un MOSFET pour commander une charge 7,4 V.

*English: flight computer for a model rocket on a perfboard — Arduino Nano, SD module, BMP280 and a MOSFET output. Logs altitude and speed to serial and `log.csv`.*

## Avancement

- [x] Schéma de câblage (`arniduo-v1/schema.html`)
- [x] Test altitude + vitesse sur moniteur série et `log.csv` (SD)
- [ ] Test du MOSFET (en attente de la pièce)
- [ ] Détection de l'apogée
- [ ] Déclenchement de la charge

## Contenu

| Dossier | Rôle |
|---|---|
| `arniduo-v1/schema.html`, `schema.svg` | Schéma et tableaux de branchement |
| `arniduo-v1/test_log/` | Projet PlatformIO de test (Nano, BMP280, SD) |

## Utilisation

1. Ouvrir `arniduo-v1/test_log/` dans VS Code avec PlatformIO.
2. Upload, puis moniteur série à 115200.

## Sécurité

La sortie MOSFET peut commander un allumeur : interrupteur d'armement, pull-down 100 kΩ sur la grille, allumeur branché en dernier, test avec une LED d'abord.
