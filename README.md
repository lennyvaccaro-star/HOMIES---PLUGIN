# HOMIES — vocal chain by LE2NY

Plugin VST3 / AU (Mac) de mix vocal en temps réel, avec 41 presets inspirés des méthodes rendues publiques autour de 10 artistes : un preset **Lead** et trois **Backs** pour chacun.

![HOMIES](docs/preview.png)

## Télécharger

Onglet **Releases** → `HOMIES-macOS.zip`. Instructions dans `INSTALL.txt`.

## La chaîne

| Module | Réglages |
|---|---|
| **Pitch & Double** | Pitch shift, Formant, Shift mix, Double, Width (l'accordage reste à ton Auto-Tune, à placer avant HOMIES) |
| **EQ** | Low cut, Mud (300 Hz), Presence (3,5 kHz), Air (11 kHz), High cut |
| **Dynamics & Color** | De-ess, FET (type 1176), Opto (type LA-2A), Drive (saturation), Lo-fi (sample rate / bits) |
| **Delay** | Delay, Feedback, Slap (~95 ms), Duck (les effets s'effacent quand la voix chante), Time (calé sur le tempo) |
| **Space & Output** | Reverb, Size, Output |

Latence : 16 ms à 48 kHz (17 ms à 44,1 kHz), compensée par le séquenceur.

## Presets

Drake, Justin Bieber, Don Toliver, Playboi Carti, Olivia Dean, Rihanna, A$AP Rocky, Kanye West, Mk.gee, Dijon : Lead + Back 1/2/3 (doubles, harmonies, adlibs, ou effets propres à l'artiste : baby voice, screwed, 808s robot…).

Ce sont des interprétations de techniques décrites en interview ou en presse, pas les réglages exacts des disques. Les noms d'artistes sont des marques/identités protégées : à remplacer par des noms de code avant toute vente.

## Compiler

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
