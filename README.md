# HOMIES — gang vocal by LE2NY

Plugin VST3 / AU (Mac) qui transforme une voix seule en chœur : enfants, femmes, hommes, ou n'importe quel mélange des trois.

![HOMIES](docs/preview.png)

## Télécharger

Onglet **Releases** → `HOMIES-macOS.zip` (reconstruit automatiquement à chaque modification du code). Instructions dans `INSTALL.txt`.

## Réglages

| Section | Rôle |
|---|---|
| **Key / Scale** | tonalité du morceau, pour que les harmonies restent dans la gamme |
| **Kids / Women / Men** | *Level* de chaque pupitre (0 = coupé), *Tone* (formants ±4 demi-tons), *Octave* (-1 / 0 / +1), *Harmony* (unisson, tierce/quinte/sixte au-dessus, tierce/quarte/sixte en dessous) |
| **Voices** | nombre de chanteurs par pupitre (1 à 12) |
| **Width** | étalement stéréo des chanteurs |
| **Loose** | serré (chœur pro, tous ensemble) → lâché (gang vocal, foule) |
| **Detune** | dérive de justesse de chaque chanteur (cents) |
| **Air** | brillance du chœur |
| **Room / Reverb** | taille de la pièce et quantité de réverbe |
| **Lead / Choir** | volume de ta voix d'origine et du chœur |
| **Output** | volume général |

Astuce : pour un pur gang vocal, mets *Lead* à 0 % sur une piste dédiée.

## Comment ça marche

1. **Vocodeur de phase** (FFT 2048, recouvrement ×4) : la voix est analysée une seule fois par trame, puis resynthétisée séparément pour chaque chanteur (jusqu'à 36), chacun avec son timbre, sa dérive de justesse et ses phases de départ : pas de copies retardées, donc pas d'effet chorus, avec hauteur et formants réglés séparément. L'enveloppe spectrale est estimée par la méthode « true envelope » (lissage cepstral itératif).
2. **Harmonies** : la hauteur de la voix est détectée (YIN) à chaque trame ; chaque pupitre est décalé du nombre de degrés choisi dans la gamme (Key/Scale), comme un harmoniseur diatonique.
3. **Chanteurs** : chacun a son propre décalage d'attaque, sa respiration de volume, son placement stéréo et un léger filtre.
4. Passe-haut selon le pupitre le plus grave, étagère d'aigus (*Air*), réverbe, mélange avec la voix d'origine compensée en latence.

Latence : 1536 échantillons (≈32 ms à 48 kHz), compensée automatiquement par FL Studio.

## Compiler soi-même

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

JUCE 8 est téléchargé automatiquement par CMake. Le moteur audio (`Source/ChoirDSP.h`) est en C++ pur, sans JUCE.
