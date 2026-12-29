# Building from source

Run from the repository root on x86-64 Linux. The direct build uses Bash, Python 3, g++ (C++17), MinGW-w64 POSIX x64 and Android NDK r27c. Offscreen tests require Mesa EGL, GLES2 headers and libraries. On Ubuntu install g++-mingw-w64-x86-64-posix, libegl-dev, libgles-dev and libgl1-mesa-dri.

Use xbmc/xbmc headers from the Piers revision pinned in the workflow.

| Series | Commit | Visualization API |
| --- | --- | --- |
| Piers | 6f3170b16c97ed2c5c25a515206b203ae2ad5c79 | 5.0.0 |

With the selected checkout at ../xbmc and the extracted NDK at ../android-ndk-r27c:

```bash
export ANDROID_NDK_HOME="$(realpath ../android-ndk-r27c)"
SDK="$(realpath ../xbmc/xbmc/addons/kodi-dev-kit/include)"
bash scripts/test.sh "$SDK"
for target in android-aarch64 android-armv7 windows-x86_64; do
  bash scripts/build.sh "$SDK" "$target"
done
```

Installable archives are written to dist/. Run bash scripts/test.sh without arguments for DSP, motion and palette tests only. The full test writes two offscreen frames to build/. Use ImageMagick to convert the PPM files to PNG. The Evolving test reads the monotonic clock, so colors vary with time.

The top-level CMakeLists.txt is for the Kodi binary add-on development environment. The direct build and the upstream CMake build are separate paths. Validate the latter with Team Kodi before submission. No CI job publishes a release.
