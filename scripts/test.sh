#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
python3 tests/translations.py
for t in test motion optimized; do
 g++ -std=c++17 -O2 -pthread -Isrc "tests/$t.cpp" src/Spectrum.cpp -o "build/$t"
 "build/$t"
done
g++ -std=c++17 -O2 -pthread tests/palette.cpp -o build/palette
build/palette
if [[ $# -gt 0 ]];then
 grep -Eq 'define +ADDON_INSTANCE_VERSION_VISUALIZATION +"5[.]' "$1/kodi/versions.h"
 for t in smoke capture;do
 g++ -O2 -pthread -std=c++17 -I"$1" -Isrc -DHAS_GLES=2 "tests/$t.cpp" src/RendererGL.cpp src/Spectrum.cpp src/Addon.cpp -l:libEGL.so.1 -l:libGLESv2.so.2 -o "build/$t"
 (cd build; EGL_PLATFORM=surfaceless MESA_GLES_VERSION_OVERRIDE=2.0 "./$t")
 done
fi
