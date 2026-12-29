<img src="visualization.spectrumaudio/resources/icon.png" width="92" alt="Spectrum Audio icon">

# Spectrum Audio for Kodi

A scrolling spectrogram for Kodi music playback. Read time from left to right, frequency from bottom to top and signal level from dark to bright. Switch to vertical scrolling or a logarithmic scale in the add-on settings.

![Spectrum Audio in Kodi, red and orange spectrogram](visualization.spectrumaudio/resources/spectrum-1.jpg)

*Spectrum Audio during music playback in Kodi.*

## Install Spectrum Audio

1. Check the Kodi major version and the architecture of the installed app. This project targets **Kodi 22 Piers**. Select **Android ARM64** (aarch64), **Android ARM32** (armv7) or **Windows x64**. Use the same architecture as Kodi.
2. Keep the matching visualization.spectrumaudio ZIP intact. If downloading a CI artifact, extract the outer artifact once.
3. In Kodi, open Add-ons → Install from zip file. Use only a trusted build. Select Spectrum Audio as the music visualization and start music in full screen.
4. Existing settings may persist. Reset add-on settings to try the defaults.

**Version 1.0.0** · Kodi 22 Piers. See [test plan](docs/TESTING.md) and [release notes](CHANGELOG.md).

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

## Apple platforms

Experimental [Apple build support](docs/APPLE.md) covers macOS, iOS/iPadOS and tvOS. Apple builds still need compilation and playback testing. Apple packages are excluded from 1.0.0 releases.
