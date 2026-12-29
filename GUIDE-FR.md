# Spectrum Audio pour Kodi 22 Piers

## Réglages du spectrogramme

**Taille de la FFT** — Une grande FFT distingue mieux les fréquences proches. Une petite FFT montre mieux les sons brefs. Tout changement efface le tracé.

**Durée visible (s)** — Seules les secondes affichées sont conservées. Une durée plus longue ralentit le défilement et utilise plus de mémoire. Tout changement efface le tracé.

**Échelle des fréquences** — L’échelle linéaire donne le même espace à chaque intervalle de même largeur en Hz. La logarithmique agrandit les graves et donne autant de place à chaque octave.

**Défilement** — En horizontal, le tracé défile vers la gauche, graves en bas. En vertical, il descend, graves à gauche.

**Palette** — Associe une couleur à chaque niveau sonore. La palette Évolutive recolore toute l’image sur un cycle de 20 minutes, sans rotation.

**Luminosité (%)** — Règle la luminosité du spectrogramme sans modifier le volume sonore ni le seuil de détection.

**Fréquence minimale (Hz)** — Masque les fréquences plus basses. Augmente cette valeur pour isoler les aigus. Elle doit rester inférieure au maximum.

**Fréquence maximale (Hz)** — Masque les fréquences plus hautes. Réduis cette valeur pour agrandir les graves. La limite réelle est la moitié de la fréquence d’échantillonnage.

**Niveau minimal (dBFS)** — Sous ce seuil, le tracé est noir. Une valeur plus négative révèle les sons faibles et le bruit de fond.

**Niveau maximal (dBFS)** — La couleur la plus lumineuse apparaît dès ce niveau. Abaisse-le pour éclaircir les passages faibles. Il doit rester supérieur au minimum.



## Paliers de la version 1.0.0

Les dix réglages utilisent les flèches de Kodi. Les valeurs par défaut s’appliquent après une nouvelle installation ou une réinitialisation des réglages.

- Fréquence minimale du réglage manuel et du profil Musique par défaut — 30 Hz. Pas de 10 Hz de 0 à 100 Hz puis de 50 Hz jusqu’à 1 000 Hz. En échelle logarithmique, le tracé commence au minimum à 1 Hz.
- Durée visible — de 5 à 30 s par 5 s, puis 40, 50, 60, 75, 90, 105, 120, 150, 180, 210, 240, 270 et 300 s.
- Luminosité — de 0 à 100 % par pas de 5 points.
- Niveaux — de −150 à −20 dBFS pour le minimum et de −60 à 0 dBFS pour le maximum, par pas de 5 dB. Garde le maximum au-dessus du minimum.
