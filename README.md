Zoop Decomp
===========

A decompile of Zoop (1995, DOS, Hookstone / Viacom New Media) into readable C, and a port of it to modern systems.  
The goal is the same as the Operation Carnage decomp: source that builds back to the original GLOAD.EXE, and a PC and Android port of it.

Source layout:
- `decomp/src`: the decompilation as it is, kept for reference: it matches the original program and is what the byte matching works on
- `src/game`: the port's copy of it, which can change for modern features (it started identical; the on-screen keyboard for names is the first change)
- `src/port`, `src/sys`: DOS compatibility, SDL2, the Miles AIL replacement, OPL3

`cmake -DZOOP_ORIGINAL=ON` builds the port from `decomp/src` instead, to play the untouched code.

This is an unofficial fan project. No game data is included.  
You will need the game files from a licensed copy in order to play it.

Status
------
The whole game is decompiled to C and the PC port plays it. See [decomp/README.md](decomp/README.md) for the decomp.

- [x] Map of the exe: game code, sprite blitter, Miles AIL 3.03, UniVBE, Watcom C runtime
- [x] Tools: LE loader, function finder, disassembly viewer, OBJ compare
- [x] File formats (see [docs/FORMATS.md](docs/FORMATS.md))
- [x] Main module (`decomp/src/zoop.c`, 130 functions)
- [x] Graphics and sound (`gfxsound.c`), sprite blitter (`gfxcomp8.asm`, byte exact, and `gfxcomp8.c`)
- [x] Front end: title, menus, options, keys, high scores, network lobby (`front.c`, 53 functions)
- [ ] Byte exact build with WATCOM C/C++ 10.0a: 165 of 207 functions identical so far (see [decomp/README.md](decomp/README.md#progress))
- [x] PC port with SDL2: Linux builds and plays, with OPL3 music and the sampled sound effects
- [x] Windows: tested (sound, music, full screen, controller)
- [ ] Steam Deck tested on the real thing
- Network play (IPX) is not part of the port; the menu item is hidden in the shipped game too
- [x] Touch controls (Android, and touch screens on PC and Steam Deck)
- [x] Android build: `android/` makes an APK (arm64, armv7, x86_64)
- [ ] Android tested on a device

Game Files
----------
Copy these from your Zoop folder:  
GFX folder (all .IMX and .PAL files, and ZOOP.OUT), SFX folder (all .XMI files and ZOOP.WVL), ZOOP.WVL, SAMPLE.AD, SAMPLE.OPL, SAMPLE.BNK

The decomp also needs GLOAD.EXE, the game's program file.

Building
--------
    cmake -S . -B build
    cmake --build build --config Release

SDL2 is downloaded if it is not installed. `tools/release.sh` makes the Linux (and Steam Deck) and Windows packages, with SDL2 built in. Run `zoop` with the game folder next to it, in a Zoop95 folder next to it, or give the folder: `zoop path/to/Zoop95`.  
F11 or Alt+Enter toggles full screen.

Game controllers (and handhelds such as the Steam Deck or Android ones like the Retroid Pocket) work everywhere, in the menus and in play, with no setup:
D-pad or left stick moves, A / B / X / Y fire (and skip the screens between levels), Start pauses, Back/Select is Esc (leaves a game; on the title screen it quits).
The controller presses the game's keys, so keep "Keyboard" as the control method in Options. Choosing "Joystick" there also works.

Touch on Android (after Descent GX's): a d-pad and Fire beside the picture, with Esc, Pause and a ⚙ settings button in the corners.
The d-pad takes the arrow nearest your thumb, one direction at a time as the game moves, and your thumb can slide over to another without lifting.
⚙ pauses the game and opens the settings: Edit layout (drag a control to move it; Bigger, Smaller, Change, Remove, Add, Reset),
Show (Automatic: shown once you touch the screen, hidden when a gamepad is used; Always; Off, the ⚙ button alone), Size, Opacity, Vibrate.
A d-pad can be changed to a stick (where your thumb lands is its middle). The controls press the keys set up in the game's options, so they work in the menus and in play.
On a PC touch screen, simpler controls appear in the black bars once the screen is touched (`ZOOP_TOUCH=1` shows them from the start).

### Android
Needs the Android SDK with NDK 26.3.11579264 and CMake 3.22.1 (Android Studio installs them), and Java 17 or later:

    cd android
    ./gradlew assembleDebug

The first build downloads SDL2's source, whose Java activity the app uses. Install `app/build/outputs/apk/debug/app-debug.apk` and start it:
the first time, it asks for your Zoop folder (the one with the GFX and SFX folders and SAMPLE.AD) and copies it into the app (about 4 MB).
Choose Folder opens the system folder picker; Type Folder Path is for devices without one. To pick other files later, long-press the icon and choose
Change game files. You can still copy the files by hand into `Android/data/io.github.wootbeer.zoop/files` instead. Back is Esc. A controller works too. When you make the high score table, the on-screen keyboard pops up for your name
(tap the screen to bring it back; where Android's can't show, such as handhelds whose controls count as a keyboard, Zoop's own appears).
The d-pad still works too: up/down change the letter, A confirms.

Settings and high scores (ZOOP.SET, HISCCON.DAT, HISCLEV.DAT) are saved in your user folder, so the game folder can be read only:  
`%APPDATA%\ZoopDecomp\Zoop` on Windows, `~/.local/share/ZoopDecomp/Zoop` on Linux. The files are the same as the original's.

Licenses
--------
The port uses SDL2 (zlib license) and Nuked OPL3 (LGPL 2.1); see [licenses](licenses).
