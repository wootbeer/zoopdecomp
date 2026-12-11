#!/bin/sh
# Builds the release packages into release/:
#   zoop-linux-x86_64.tar.gz  (also for the Steam Deck)
#   zoop-windows-x64.zip      (needs MinGW-w64)
#   zoop-android.apk          (needs ANDROID_HOME; debug signed, for sideloading)
# SDL2 is built from source and linked in, so the programs need nothing
# installed. No game files are included.
set -e
cd "$(dirname "$0")/.."
root=$(pwd)
mkdir -p release

docs() {
	cp README.md "$1/"
	cp -r licenses "$1/"
}

# Linux
cmake -S . -B build-rel-linux -DCMAKE_BUILD_TYPE=Release -DZOOP_STATIC_SDL2=ON
cmake --build build-rel-linux --parallel
rm -rf release/zoop-linux-x86_64
mkdir -p release/zoop-linux-x86_64
cp build-rel-linux/zoop release/zoop-linux-x86_64/
strip release/zoop-linux-x86_64/zoop
docs release/zoop-linux-x86_64
(cd release && tar czf zoop-linux-x86_64.tar.gz zoop-linux-x86_64)

# Windows
if command -v x86_64-w64-mingw32-gcc >/dev/null; then
	cmake -S . -B build-rel-win -DCMAKE_BUILD_TYPE=Release -DZOOP_STATIC_SDL2=ON \
		-DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64.cmake"
	cmake --build build-rel-win --parallel
	rm -rf release/zoop-windows-x64
	mkdir -p release/zoop-windows-x64
	cp build-rel-win/zoop.exe release/zoop-windows-x64/
	x86_64-w64-mingw32-strip release/zoop-windows-x64/zoop.exe
	docs release/zoop-windows-x64
	(cd release && rm -f zoop-windows-x64.zip && zip -qr zoop-windows-x64.zip zoop-windows-x64)
else
	echo "x86_64-w64-mingw32-gcc not found: skipping the Windows build"
fi

# Android
if [ -n "$ANDROID_HOME" ]; then
	(cd android && ./gradlew assembleDebug --console=plain -q)
	cp android/app/build/outputs/apk/debug/app-debug.apk release/zoop-android.apk
else
	echo "ANDROID_HOME not set: skipping the Android build"
fi

ls -l release/*.tar.gz release/*.zip release/*.apk 2>/dev/null
