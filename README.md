Zoop Decomp
===========

A decompile of Zoop (1995, DOS, Hookstone / Viacom New Media) into readable C, and a port of it to modern systems.  
The goal is the same as the Operation Carnage decomp: source that builds back to the original GLOAD.EXE, and a PC and Android port that runs that same code.

This is an unofficial fan project. No game data is included.  
You will need the game files from a licensed copy in order to play it.

Status
------
Early. See [decomp/README.md](decomp/README.md) for what is done.

- [x] Map of the exe: game code, sprite blitter, Miles AIL 3.03, UniVBE, Watcom C runtime
- [x] Tools: LE loader, function finder, disassembly viewer, OBJ compare
- [x] File formats (see [docs/FORMATS.md](docs/FORMATS.md))
- [ ] Main module (ZOOP)
- [ ] Graphics and sound modules
- [ ] Front end (title, options, keys, players, high scores)
- [ ] PC port (Windows, Linux, Steam Deck) with SDL2
- [ ] Android port

Game Files
----------
Copy these from your Zoop folder:  
GFX folder (all .IMX and .PAL files, and ZOOP.OUT), SFX folder (all .XMI files and ZOOP.WVL), ZOOP.WVL, SAMPLE.AD, SAMPLE.OPL, SAMPLE.BNK

The decomp also needs GLOAD.EXE, the game's program file.

Settings and high scores are saved to ZOOP.SET, HISCCON.DAT and HISCLEV.DAT in the game folder, same as the original.
