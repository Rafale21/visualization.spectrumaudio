#!/usr/bin/env bash
# Compile and link against real Apple SDKs. Experimental packaging without distribution signing.
set -euo pipefail
headers=$(cd "${1:?Kodi include directory required}" && pwd)
cd "$(dirname "$0")/.."
sdk=${2:?SDK required}
arch=${3:?architecture required}
case "$sdk-$arch" in
  macosx-arm64|macosx-x86_64)
    triple="$arch-apple-macos12.0"; framework=OpenGL
    defs=(-DHAS_GL=1 -DTARGET_DARWIN_OSX) ;;
  iphoneos-arm64)
    triple=arm64-apple-ios15.0; framework=OpenGLES
    defs=(-DHAS_GLES=2 -DTARGET_DARWIN_EMBEDDED -DTARGET_DARWIN_IOS) ;;
  appletvos-arm64)
    triple=arm64-apple-tvos15.0; framework=OpenGLES
    defs=(-DHAS_GLES=2 -DTARGET_DARWIN_EMBEDDED -DTARGET_DARWIN_TVOS) ;;
  *) exit 2 ;;
esac
out="build/apple/$sdk-$arch"
mkdir -p "$out"
case "$sdk" in
  macosx) target="osx-$arch" ;;
  iphoneos) target=ios-aarch64 ;;
  appletvos) target=tvos-aarch64 ;;
esac
lib=visualization.spectrumaudio.dylib
root=$(xcrun --sdk "$sdk" --show-sdk-path)
xcrun --sdk "$sdk" clang++ -isysroot "$root" -target "$triple" -std=c++17 -O2 -dynamiclib \
 -I"$headers" -DTARGET_DARWIN -DTARGET_POSIX -DGL_SILENCE_DEPRECATION -DGLES_SILENCE_DEPRECATION \
 -DBUILD_KODI_ADDON -DADDON_GLOBAL_VERSION_MAIN_USED -DADDON_GLOBAL_VERSION_GUI_USED \
 -DADDON_INSTANCE_VERSION_VISUALIZATION_USED "${defs[@]}" src/Addon.cpp src/Spectrum.cpp src/RendererGL.cpp \
 -framework "$framework" -install_name "@rpath/$lib" -o "$out/$lib"
xcrun lipo "$out/$lib" -verify_arch "$arch"
xcrun nm -gU "$out/$lib" > "$out/exports"
for fn in ADDON_Create ADDON_GetTypeVersion ADDON_GetTypeMinVersion; do
  grep -E "[[:space:]]_${fn}$" "$out/exports"
done
python3 scripts/package.py "$headers" "$target" "$out/$lib" 22
