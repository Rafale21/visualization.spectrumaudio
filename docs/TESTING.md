# Validation record • 1.0.0

Local Linux checks passed with Piers headers: stereo phase opposition, sine frequency and amplitude, partial input blocks, silence, brightness, palette cycle, scrolling at simulated 60/120 Hz with 44.1/48 kHz audio, and offscreen Mesa OpenGL ES 2.0 rendering in both directions. The published screenshots are real captures from Kodi. Offscreen tests use synthetic signals. All three cross-builds produced native binaries. Hosted Actions, Kodi's own CMake build and device playback are not yet verified.

## Run on each available device

Record Kodi version, OS, CPU architecture of Kodi, output refresh rate, build filename and result. Keep untested combinations marked pending.

| Kodi | Android ARM64 | Android ARMv7 | Windows x64 |
|---|---|---|---|
| 22 | Pending | Pending | Pending |

- Test an upgrade from the preview and a clean configuration. Check all ten spinners with the remote, including 30 Hz by default, 30 → 20 → 10 → 0 Hz and back, 90 → 100 → 150 Hz and back, and the 1000 Hz endpoint. Confirm the settings and labels and help in multiple languages.
- Play a local stereo track full screen. Check playback for at least 20 minutes, including track changes, pause/resume and seeking. Check scrolling and audio continuity.
- Toggle Music and Exploration, both orientations and the five palettes. Change duration and FFT size while playing. Verify a fresh history after changing the FFT.
- Switch visualizations, exit full screen and return. Look for a black screen or graphics corruption.
- If a test fails, include a short sanitized Kodi log excerpt, the exact error and reproduction steps. Remove usernames, tokens and media paths.
