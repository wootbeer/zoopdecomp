Zoop Decomp
===========

A decompile of Zoop (1995, DOS, Hookstone / Viacom New Media) into readable C, and a port of it to modern systems.  
The goal is the same as the Operation Carnage decomp: source that builds back to the original GLOAD.EXE, and a PC and Android port that runs that same code.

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
- [x] Front end: title, menus, options, keys, high scores, network lobby (`front.c`, 52 functions)
- [ ] Byte exact build: needs Watcom C/C++ 10.0 (Open Watcom 2 gives close but not identical code)
- [x] PC port with SDL2: Linux builds and plays, with OPL3 music and the sampled sound effects
- [ ] PC port: Windows and Steam Deck builds tested
- [ ] Network play (IPX): not ported, the menu item is hidden in the shipped game too
- [ ] Android port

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
F11 or Alt+Enter toggles full screen. A game controller works as the joystick.

Settings and high scores (ZOOP.SET, HISCCON.DAT, HISCLEV.DAT) are saved in your user folder, so the game folder can be read only:  
`%APPDATA%\ZoopDecomp\Zoop` on Windows, `~/.local/share/ZoopDecomp/Zoop` on Linux. The files are the same as the original's.

Licenses
--------
The port uses SDL2 (zlib license) and Nuked OPL3 (LGPL 2.1); see [licenses](licenses).
