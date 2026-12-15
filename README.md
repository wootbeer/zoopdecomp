Zoop Decomp
===========

Zoop (1995, DOS) decompiled to C and ported to Windows, Linux, Steam Deck and Android.

You will need the game files from a licensed copy in order to play it.

Unofficial fan project, not affiliated with the rights holders. **No game data is included.**

What's new in each release is in [CHANGELOG.md](CHANGELOG.md).

Features
--------
- Runs on Windows, Linux, Steam Deck and Android, no DOS or DOSBox needed
- Window or full screen, scaled to fit
- Game controllers with no setup, including handhelds like the Steam Deck and Retroid Pocket
- Touch controls on Android you can move and resize
- On-screen keyboard for the high score table on Android
- Music through an emulated OPL3 sound card, with the game's sound effects
- The whole game decompiled to readable C, 197 of 210 functions matching the original byte for byte

Game Files
----------
Copy these from your Zoop folder (the one with GLOAD.EXE):
- the `GFX` folder
- the `SFX` folder
- `ZOOP.WVL`, `SAMPLE.AD`, `SAMPLE.OPL`, `SAMPLE.BNK`

Windows and Linux
-----------------
Unzip the release and put the game files next to `zoop`, or in a `Zoop95` folder next to it.
You can also give the folder: `zoop path/to/Zoop95`.

F11 or Alt+Enter switches full screen. `--fullscreen` starts in full screen.

Settings and high scores are saved in your user folder, so the game folder can be read only:
- Windows: `%APPDATA%\ZoopDecomp\Zoop`
- Linux: `~/.local/share/ZoopDecomp/Zoop`

The Linux build is made in Valve's Steam Runtime, so it runs on most distros from 2019 on.

Steam Deck
----------
1. In Desktop Mode, unzip `zoop-0.1-linux-x86_64.tar.gz` somewhere, for example `~/Games/Zoop`.
2. Put the game files in a `Zoop95` folder next to `zoop`.
3. In Steam, **Add a Non-Steam Game**, browse to `zoop` and add it. `zoop.png` can be used as its icon.
4. Go back to Game Mode and play.

It starts in full screen and the Deck's controls work as a controller.

Android
-------
Install the APK and open Zoop. The first time, it asks for your Zoop folder and copies the game files into the app (about 4 MB).
**Choose Folder** opens the folder picker; **Type Folder Path** is for devices without one.
To pick other files later, long-press the icon and choose **Change game files**.

Back is Esc. A controller works too.

When you make the high score table, the on-screen keyboard pops up for your name. Tap the screen to bring it back.
If Android's keyboard can't show, such as on handhelds whose controls count as a keyboard, Zoop's own appears.

Controls
--------
Keyboard: arrow keys move, Ctrl fires, P pauses, Esc quits. They can be changed in Options > Keyboard.

Controller:
- D-pad or left stick: move
- A / B / X / Y: fire, and skip the screens between levels
- Start: pause
- Back / Select: Esc (leaves a game; on the title screen it quits)

The controller presses the game's keys, so keep "Keyboard" as the control method in Options.

Touch (Android): a d-pad and Fire, with Esc, Pause and ⚙ in the corners.
⚙ pauses and opens the settings:
- Edit layout: drag a control to move it; Bigger, Smaller, Change, Remove, Add, Reset
- Show: Automatic (shown once you touch the screen, hidden when a controller is used), Always, or Off (just ⚙)
- Size, Opacity, Vibrate

A d-pad can be changed to a stick.
On a PC or Steam Deck touch screen, simpler controls appear in the black bars once you touch the screen (`ZOOP_TOUCH=1` shows them from the start).

Network play (IPX) is not in the port.

Building
--------
    cmake -S . -B build
    cmake --build build --config Release

SDL2 is downloaded and built in if it isn't installed.
`cmake -DZOOP_ORIGINAL=ON` builds from the untouched decompilation instead of the port's copy.

`tools/release.sh` makes the release packages:
- Linux: built in the Steam Runtime if Docker or Podman is installed
- Windows: needs MinGW-w64
- Android: needs `ANDROID_HOME`

### Android
Needs the Android SDK with NDK 26.3.11579264 and CMake 3.22.1 (Android Studio installs them), and Java 17 or later:

    cd android
    ./gradlew assembleDebug

For a signed release build, copy `android/keystore.properties.example` to `android/keystore.properties`, fill it in, then run `./gradlew assembleRelease`.
Keep the keystore and that file out of the repo.

Releases
--------
GitHub builds every push. Pushing a version tag (`v0.1`, the same as `versionName` in `android/app/build.gradle`)
also publishes a release with the Linux, Windows and signed Android builds, and that version's part of the changelog.
The APK is signed with these repository secrets (Settings > Secrets and variables > Actions):
- `ZOOP_KEYSTORE_BASE64`: the .jks file in base64
- `ZOOP_KEYSTORE_PASSWORD`, `ZOOP_KEY_ALIAS`, `ZOOP_KEY_PASSWORD`

Source
------
- `decomp/src`: the decompilation, kept as it is so it still matches the original program. See [decomp/README.md](decomp/README.md)
- `src/game`: the port's copy of the game, which can change for new features
- `src/port`, `src/sys`: DOS compatibility, SDL2, sound and OPL3
- `android`: the Android app
- [docs/FORMATS.md](docs/FORMATS.md): the game's file formats

License
-------
The project's own code is GPL-3.0; see [COPYING](COPYING). The game itself remains the property of its rights holders.

The port uses SDL2 (zlib license) and Nuked OPL3 (LGPL 2.1); see [licenses](licenses).
`decomp/tools/w10setup/wqsort.c` is from Open Watcom (Sybase Open Watcom Public License); it's only used by the decomp tools.
