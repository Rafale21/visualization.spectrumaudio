# [Piers] Add visualization.spectrumaudio

I am requesting an initial review of Spectrum Audio 1.0.0 for Piers. The direct cross-builds are separate from the Kodi CMake build, which still needs verification.

Spectrum Audio is a real-time PCM spectrogram for music playback in Kodi 22. It provides linear and logarithmic scales, adjustable FFT resolution, five palettes and localized help for all ten settings.

- Source [Piers branch](https://github.com/rafale21/visualization.spectrumaudio/tree/Piers)
- Tested commit [insert full commit URL]
- License GPL-2.0-or-later
- Extension point xbmc.player.musicviz, visualization API 5.0.0
- [Builds](https://github.com/rafale21/visualization.spectrumaudio/actions) — [insert specific passing run URL]
- [Kodi screenshot](https://github.com/rafale21/visualization.spectrumaudio/blob/Piers/visualization.spectrumaudio/resources/spectrum-1.jpg)
- Device tests [list actual devices, Kodi versions, architectures, results and untested targets]
- Proposed platforms are Android and Windows. Our 1.0.0 packages target ARM64 and ARMv7 on Android and x64 on Windows. Apple targets remain experimental and are excluded from this proposal.

Could you review the platform selection, any additional build requirements and the preferred hosting arrangements for inclusion in the Piers binary repository?
