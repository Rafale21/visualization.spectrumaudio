<img src="visualization.spectrumaudio/resources/icon.png" width="92" alt="Spectrum Audio icon">

# Spectrum Audio for Kodi

A scrolling spectrogram for Kodi music playback. Read time from left to right, frequency from bottom to top and signal level from dark to bright. Switch to vertical scrolling or a logarithmic scale in the add-on settings.

## Downloads · [1.0.0](https://github.com/Rafale21/visualization.spectrumaudio/releases/tag/v1.0.0) for Kodi 22 Piers

Choose the architecture of **your installed Kodi app**. For 64-bit Kodi on NVIDIA Shield TV, use the first row.

| Platform | Architecture | Public ZIP | Playback in Kodi |
| --- | --- | --- | --- |
| Android TV & Android | ARM64 · 64-bit | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-android-aarch64.zip) | Tested on NVIDIA Shield TV |
| Windows | x64 | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-windows-x86_64.zip) | Tested on Windows · MinGW build |
| Android TV & Android | ARMv7 · 32-bit | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-android-armv7.zip) | Compiled · No device test |

[SHA-256 checksums for Windows and Android only](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/SHA256SUMS.txt)

### Experimental downloads · No playback tests in Kodi

These seven builds are available for testing. Compilation succeeded for all seven. Installation and playback in Kodi still need verification on each platform.

| Platform | Architecture | Public ZIP | Checks completed |
| --- | --- | --- | --- |
| Linux | x86-64 · OpenGL | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-experimental-linux-x86_64.zip) | Audio, library loading and offscreen rendering |
| Linux | ARM64 · OpenGL ES | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-experimental-linux-aarch64.zip) | Audio and library loading under QEMU |
| Linux | ARMv7 hard-float · OpenGL ES | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-experimental-linux-armv7.zip) | Audio and library loading under QEMU |
| macOS | Apple Silicon | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-experimental-osx-arm64.zip) | Build and packaging only |
| macOS | Intel x64 | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-experimental-osx-x86_64.zip) | Build and packaging only |
| Apple TV · tvOS | ARM64 | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-experimental-tvos-aarch64.zip) | Build and packaging only |
| iPhone & iPad | ARM64 | [Download ZIP](https://github.com/Rafale21/visualization.spectrumaudio/releases/download/v1.0.0/visualization.spectrumaudio-1.0.0-Piers-experimental-ios-aarch64.zip) | Build and packaging only |

**Apple TV, iPhone and iPad** — These packages are for developers. The add-on may need to be bundled with Kodi and signed before it can run. [Apple build notes](docs/APPLE.md)

**Linux** — Check your graphics backend and distribution. These builds require glibc 2.38 and GLIBCXX_3.4.30 or later. Some Kodi packages and systems such as LibreELEC may need a distribution-specific build.

## Install Spectrum Audio

1. Download the ZIP for your platform and keep it intact. Read the platform notes above before installing an experimental build.
2. On systems that support installing binary add-ons from ZIP, open **Add-ons → Install from zip file** and choose the ZIP.
3. Go to **Settings → Player → Music → Visualization**, select **Spectrum Audio** and start music in full screen.
4. If you have settings from an older build, reset the add-on settings to try the defaults.

[Report a test result or issue](https://github.com/Rafale21/visualization.spectrumaudio/issues) with your device, OS, Kodi version, ZIP filename and what happened. See the [test plan](docs/TESTING.md) and [release notes](CHANGELOG.md).

![Spectrum Audio in Kodi, red and orange spectrogram](visualization.spectrumaudio/resources/spectrum-1.jpg)

*Spectrum Audio during music playback in Kodi.*

## Explore the sound

| Control | Starting point |
| --- | --- |
| Frequency | Linear, 30 Hz–20 kHz, capped by the incoming sample rate |
| FFT | 1024 samples, Hann window, 75% overlap |
| Visible history | 10 seconds, horizontal |
| Level | −100 to 0 dBFS |
| Palette | Fire, 100% brightness |

Use the arrows on all ten settings. The lower frequency defaults to 30 Hz, with 10 Hz steps from 0 to 100 Hz and 50 Hz steps up to 1000 Hz. Brightness changes by 5 percentage points and levels by 5 dB. Duration steps increase for longer views.

Choose **Exploration** for a linear view up to Nyquist with a −120 dBFS floor. Try a larger FFT for detailed sustained tones, or a smaller FFT for short transients. **Music** restores the default frequency and level ranges. The scale can also be set manually.

![Spectrum Audio in Kodi, amber spectrogram](visualization.spectrumaudio/resources/spectrum-2.jpg)

Fire, Amber, Green, Monochrome and Evolving are available. Evolving recolors the full visible spectrum over a 20-minute cycle without rotating the image. It is a visual effect, not a panel maintenance function.

## How it works

The audio callback uses a bounded non-blocking queue. If the renderer falls behind, visualization samples can be dropped. A packed stereo FFT preserves the stronger channel at each frequency. Mono is supported. For multichannel input only the first two channels are analyzed. Only the visible duration is retained. The spectral buffer is capped at 32 MiB by aggregating peaks when needed. Changing duration or FFT size, or starting a new track, clears the display. Each of the ten controls has help text in 18 languages (26 locales).

Analysis runs on a separate worker thread. FFT stages use NEON on supported ARM builds and runtime-dispatched AVX2 on x86-64 GCC builds, with a portable fallback. The renderer uses 512, 1024 or 2048 frequency samples depending on the initial viewport, and 2048 time slots. One byte per sample plus a 256-entry color lookup table lets the GPU recolor previous strips without recomputing the FFT. Only new strips are uploaded during normal playback. The GPU scrolls a circular texture using elapsed time and a small visual delay. The add-on uses the audio Kodi supplies. It does not record from the microphone or send data over the network.

[Build instructions](docs/BUILD.md) · [License](LICENSE) · GPL-2.0-or-later
