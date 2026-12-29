#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
sdk=$(realpath "${1:?Provide Kodi include directory}")
target=${2:?Provide android-aarch64, android-armv7 or windows-x86_64}
flags=(-I"$sdk" -std=c++17 -O3 -shared -DBUILD_KODI_ADDON -DADDON_GLOBAL_VERSION_MAIN_USED -DADDON_INSTANCE_VERSION_VISUALIZATION_USED -DADDON_GLOBAL_VERSION_GUI_USED src/Addon.cpp src/Spectrum.cpp)
case $(awk '$2=="ADDON_INSTANCE_VERSION_VISUALIZATION"{print $3}' "$sdk/kodi/versions.h") in
 '"5.0.0"') major=22; flags+=(-pthread) ;;
 *) echo "Unsupported Kodi visualization ABI"; exit 1 ;;
esac
out="build/$major-$target"
mkdir -p "$out" dist
case $target in
 windows-x86_64)
 file="$out/visualization.spectrumaudio.dll"
 x86_64-w64-mingw32-g++-posix "${flags[@]}" -static -s -DNOMINMAX -DTARGET_WINDOWS src/RendererDX.cpp -ld3d11 -ld3dcompiler -o "$file" ;;
 android-armv7|android-aarch64)
 file="$out/libvisualization.spectrumaudio.so"
 cpu=aarch64-linux-android21
 if [[ $target == android-armv7 ]]; then cpu=armv7a-linux-androideabi21; fi
 "$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/$cpu-clang++" "${flags[@]}" -fPIC -fvisibility=hidden -static-libstdc++ -DHAS_GLES=2 -DTARGET_ANDROID -DTARGET_LINUX -DTARGET_POSIX src/RendererGL.cpp -lGLESv2 -Wl,-z,max-page-size=16384,--no-undefined,-soname,libvisualization.spectrumaudio.so -s -o "$file" ;;
 *) exit 2 ;;
esac
python3 scripts/package.py "$sdk" "$target" "$file" "$major"
