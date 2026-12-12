#!/bin/sh
# Builds the release packages into release/:
#   zoop-VERSION-linux-x86_64.tar.gz  Linux and Steam Deck
#   zoop-VERSION-windows-x64.zip      needs MinGW-w64
#   zoop-VERSION-android.apk          needs ANDROID_HOME; signed with android/keystore.properties if it is there
# SDL2 is built in, so nothing else needs installing. No game files are included.
#
# The Linux build runs in Valve's Steam Runtime (sniper) with Docker or Podman when one is
# installed, so it runs on SteamOS, in Steam and on any distro from about 2019 on.
# Without them it builds on this system, which only runs on systems as new as this one.
set -e
cd "$(dirname "$0")/.."
root=$(pwd)
sdl=2.32.10
version=$(sed -n "s/.*versionName '\(.*\)'.*/\1/p" android/app/build.gradle)
sniper=registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest
mkdir -p release

docs() {
	cp README.md CHANGELOG.md COPYING "$1/"
	cp -r licenses "$1/"
}

# SDL2 source, shared by the builds
if [ ! -d "build-sdl2/SDL2-$sdl" ]; then
	mkdir -p build-sdl2
	curl -fL -o "build-sdl2/SDL2-$sdl.tar.gz" \
		"https://github.com/libsdl-org/SDL/releases/download/release-$sdl/SDL2-$sdl.tar.gz"
	tar xzf "build-sdl2/SDL2-$sdl.tar.gz" -C build-sdl2
fi

# Linux
runner=
for r in docker podman; do
	if command -v $r >/dev/null && $r info >/dev/null 2>&1; then runner=$r; break; fi
done
if [ -n "$runner" ]; then
	$runner run --rm -v "$root:/src" -w /src "$sniper" sh -c \
		"cmake -S . -B build-steamrt -DCMAKE_BUILD_TYPE=Release -DZOOP_STATIC_SDL2=ON \
			-DFETCHCONTENT_SOURCE_DIR_SDL2=/src/build-sdl2/SDL2-$sdl && cmake --build build-steamrt --parallel"
	linux=build-steamrt
else
	echo "Docker or Podman not found: building Linux on this system, not in the Steam Runtime"
	cmake -S . -B build-rel-linux -DCMAKE_BUILD_TYPE=Release -DZOOP_STATIC_SDL2=ON \
		-DFETCHCONTENT_SOURCE_DIR_SDL2="$root/build-sdl2/SDL2-$sdl"
	cmake --build build-rel-linux --parallel
	linux=build-rel-linux
fi
rm -rf release/zoop-linux-x86_64
mkdir -p release/zoop-linux-x86_64
cp $linux/zoop packaging/linux/zoop.png packaging/linux/zoop.desktop release/zoop-linux-x86_64/
strip release/zoop-linux-x86_64/zoop
docs release/zoop-linux-x86_64
(cd release && tar czf zoop-$version-linux-x86_64.tar.gz zoop-linux-x86_64)

# Windows
if command -v x86_64-w64-mingw32-gcc >/dev/null; then
	cmake -S . -B build-rel-win -DCMAKE_BUILD_TYPE=Release -DZOOP_STATIC_SDL2=ON \
		-DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64.cmake" \
		-DFETCHCONTENT_SOURCE_DIR_SDL2="$root/build-sdl2/SDL2-$sdl"
	cmake --build build-rel-win --parallel
	rm -rf release/zoop-windows-x64
	mkdir -p release/zoop-windows-x64
	cp build-rel-win/zoop.exe release/zoop-windows-x64/
	x86_64-w64-mingw32-strip release/zoop-windows-x64/zoop.exe
	docs release/zoop-windows-x64
	(cd release && rm -f zoop-$version-windows-x64.zip && zip -qr zoop-$version-windows-x64.zip zoop-windows-x64)
else
	echo "x86_64-w64-mingw32-gcc not found: skipping Windows"
fi

# Android
if [ -n "$ANDROID_HOME" ]; then
	if [ -f android/keystore.properties ]; then
		(cd android && ./gradlew assembleRelease --console=plain -q)
		cp android/app/build/outputs/apk/release/zoop-$version-android.apk release/
	else
		echo "android/keystore.properties not found: making a debug signed APK"
		(cd android && ./gradlew assembleDebug --console=plain -q)
		cp android/app/build/outputs/apk/debug/zoop-$version-android-debug.apk release/
	fi
else
	echo "ANDROID_HOME not set: skipping Android"
fi

ls -l release/*.tar.gz release/*.zip release/*.apk 2>/dev/null
