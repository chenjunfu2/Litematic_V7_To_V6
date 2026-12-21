#!/bin/bash
set -e

OS="$1"     # linux | macos | android
ARCH="$2"   # x64 | arm64
[ -n "$OS" ] && [ -n "$ARCH" ] || { echo "Usage: $0 <linux|macos|android> <x64|arm64>"; exit 1; }

EXTRA=()
case "$OS-$ARCH" in
  linux-x64|linux-arm64) ;; # native
  macos-x64)     EXTRA+=(-DCMAKE_OSX_ARCHITECTURES=x86_64) ;;
  macos-arm64)   EXTRA+=(-DCMAKE_OSX_ARCHITECTURES=arm64) ;;
  android-x64)   EXTRA+=(-DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake"
                         -DANDROID_ABI=x86_64 -DANDROID_PLATFORM="${ANDROID_PLATFORM:-android-21}") ;;
  android-arm64) EXTRA+=(-DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake"
                         -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM="${ANDROID_PLATFORM:-android-21}") ;;
  *) echo "Unsupported: $OS-$ARCH"; exit 1 ;;
esac

BUILD_DIR="build-$OS-$ARCH"
OUTPUT_DIR="artifacts/$OS-$ARCH"

if [[ "${CLEAN:-0}" == "1" ]]; then
  echo "Cleaning $BUILD_DIR and $OUTPUT_DIR"
  rm -rf "$BUILD_DIR" "$OUTPUT_DIR"
fi

cmake -B "$BUILD_DIR" -S . \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -g0" \
  "-DRELEASE_VERSION_TAG=${RELEASE_VERSION_TAG:-}" \
  "-DRELEASE_COMMIT_HASH=${RELEASE_COMMIT_HASH:-}" \
  "${EXTRA[@]}"

cmake --build "$BUILD_DIR" -j
cmake --install "$BUILD_DIR" --prefix "$OUTPUT_DIR" --strip #use CMAKE_STRIP
