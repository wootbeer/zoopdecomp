File Formats
============

GLOAD.EXE
---------
The game itself. A DOS/4GW LE executable built with Watcom C/C++ 10.0 (the run-time banner says 1988-1994).  
No debug info. Two objects:

| Object | Base | Size | |
|---|---|---|---|
| 1 | 0x10000 | 0x2e64d | code |
| 2 | 0x40000 | 0x102b60 | data and BSS |

All fixups are 32-bit offsets inside the exe (type 7). `decomp/tools/le.py` loads it at these bases.

Layout of the code object:

| From | To | |
|---|---|---|
| 0x10000 | 0x10d08 | Sprite data loader (ZOOP.OUT) and sound (ZOOP.WVL, XMI sound effects) |
| 0x10d08 | 0x1b988 | Main module. An older copy of its source is on the CD as ZOOP.OLD |
| 0x1b988 | 0x1e5b0 | Sprite blitter (gfxcomp8), assembly: 256 run handlers, their jump table, BlitComp8Sprite32x32 and BlitComp8SSprite32x32 |
| 0x1e5b0 | 0x23a13 | Front end: title screens, audio setup, options, keys, players, high scores, network lobby |
| 0x23a13 | 0x24ccd | AIL DOS support (FILE_read, AIL_vmm_lock; 0x23a1b-0x2433c) and Watcom stdio |
| 0x24ccd | 0x2a090 | Miles Audio Interface Library 3.03 (with parts of the Watcom C run-time) |
| 0x2a090 | 0x2ab87 | IPX network library (node table at 0x13d2d0, 60 bytes a node) |
| 0x2ab87 | 0x2ae81 | Joystick driver (JOYTime, JOYRead) |
| 0x2ae81 | 0x3e64d | Watcom C run-time, Svga driver (0x2b0f0-0x2b7d8), keyboard handler (0x2ba44), UniVBE (0x2bf4c) |

ZOOP.OLD
--------
C++ source of the main module from before the front end was added: no title screens, options or high scores, 24 sound effects instead of 50.  
The functions are in the same order as in the exe, and most of them are close to the shipped ones. It is where the names in `decomp/syms.txt` come from.  
It includes headers that are not on the CD: xtypes.h, drivers.hpp, svga.hpp, pcx.hpp, gfxcomp8.hpp, keydefs.hpp, uvbelib.h, sound.hpp, zoopnet.hpp, zoopspr.h.

.IMX
----
A 640x480 256 color PCX file with every byte XORed with 0xAA.  
Undo the XOR and it is a normal PCX (version 5, RLE, 8 bits, palette in the last 768 bytes).

.PAL
----
768 bytes, 256 colors of R, G, B, 0 to 63 (VGA DAC values).  
Screens come with three: 1 is the picture's palette, 2 and 3 are used for the colour cycling and fades.

ZOOP.OUT
--------
The sprites. Header:

| Offset | Size | |
|---|---|---|
| 0 | 8 | "OUT-DATA" |
| 8 | 2 | version, 6 |
| 10 | 2 | number of objects, 57 |
| 12 | 18 | spaces |

Then one `OBJD` chunk per object (4 byte tag, 4 byte size), each holding `USER`, `FRAM` and `GFXD` chunks: the object's settings, frame list and the frames in the compiled sprite format drawn by the blitter. Details to come with the loader (0x104a0).

ZOOP.WVL
--------
A Miles AIL wave library: an array of `WAVE_ENTRY` (from ail.h) ending with bank -1, then the sample data.

| Offset | Size | |
|---|---|---|
| 0 | 4 | bank |
| 4 | 4 | patch |
| 8 | 4 | root key |
| 12 | 4 | file offset of the sample |
| 16 | 4 | size |
| 20 | 4 | format (DIG_F_MONO_8 ...) |
| 24 | 4 | flags |
| 28 | 4 | playback rate, 22050 |

The sound effects are XMIDI sequences (SFX\*.XMI) whose notes trigger these samples through AIL's wave synthesizer.  
SFX\ZOOP.WVL is the one the game loads (`sfx\zoop.wvl`). The copy in the main folder is a little bigger and has different banks.

.XMI
----
Standard Miles XMIDI (FORM XDIR, CAT XMID). Music and sound effects.

SAMPLE.AD, SAMPLE.OPL, SAMPLE.BNK, SAMPLE.CAT
---------------------------------------------
Miles General MIDI timbres for OPL2/OPL3 cards, by The Fat Man. The port uses them to play the music the way a Sound Blaster did.

AIL.HZ
------
ail.h for AIL 3.03 (18-Jun-95), gzipped. The real header the game was built with: calling conventions and structures.

ZOOP.SET
--------
12 bytes of settings. Details to come with the front end.
