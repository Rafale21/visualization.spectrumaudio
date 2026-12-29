# Release notes

## 1.0.0

- Use arrow controls for all ten settings, default to 30 Hz with a selectable minimum of 0 Hz and include two actual Kodi screenshots.
- Target Kodi 22 Piers exclusively for Android ARM64, ARMv7 and Windows x64.
- Move FFT analysis to a worker, reuse buffers across tracks and vectorize FFT stages.
- Match history to visible duration and add localized help for all ten controls. Add adaptive frequency resolution and single-channel textures with GPU palette lookup.
- Restore the linear scale in the Music preset. Avoid identifying the default linear view as Exploration at startup.
- Include a new icon, two Kodi screenshots, English documentation, reproducible test commands and a CI workflow.
- Retain the five palettes, −100 dBFS default floor and smooth scrolling from the 0.1 series.

## 0.1 series

Introduced the real-time FFT, bilingual settings, rolling history, incremental rendering, interpolated scrolling and evolving palette.
