Decomp
======

Source in `src/` that compiles with Watcom C/C++ 10.0a to the same bytes as the game code in the original GLOAD.EXE.  
The libraries linked into it (Miles AIL 3.03, UniVBE's UVBELib, the Watcom C run-time) are not decompiled. The port replaces them.

`src/` here is kept as the decompilation of the original: changes to it are for matching only. The port builds its own copy, `../src/game`,
which can change for modern features; a fix to the decompilation (a better match, a name) can be copied over to it.

Names come from ZOOP.OLD, an older copy of the main module's source left on the CD, where a function is in it. Others are descriptive.

Setup
-----
None of these are included, you need your own copies.
- `GLOAD.EXE` from the game, in this folder (or set `ZOOP_EXE`)
- `ZOOP.OLD` from the game CD, in this folder, for reference
- Watcom C/C++ 10.0a (below), with `WATCOM10` set to it, for byte matching
- DOSBox, which runs the 10.0a compiler
- Open Watcom 2.0 (or set `WATCOM`), only to get close without 10.0a
- Python 3 with capstone and unicorn (`pip install capstone unicorn`)

### Watcom C/C++ 10.0a
The compiler is not included. The 10.0a CD has an installed copy in its `WATCOM` folder, which is all that is needed:

    cp -r /path/to/cd/WATCOM /path/to/watcom10a
    export WATCOM10=/path/to/watcom10a
    tools/build.sh src/zoop.c

`tools/build.sh` runs `binb\wpp386.exe` under DOSBox with 63 MB of memory (with DOSBox's default 16 MB, DOS/4GW swaps and zoop.c takes minutes).

The earlier "10.0 Limited Availability" CD has a beta code generator and matches fewer functions.
For that CD, `python3 tools/w10setup/install.py /path/to/cd /path/to/watcom10` unpacks bin, binb, h and lib386 from the CD's install packs without running the installer.
The packs are LZSS with Huffman coding (the same format as Open Watcom's `wpack`, which `wunpack.c` follows), but the 1994 tables were built with the CLIB `qsort` of the time,
which orders equal keys differently from Open Watcom's, so `sortemu.py` runs the one in the CD's `NTSETUP.EXE` under unicorn to get the same code order.
`wqsort.c` is Open Watcom's (Sybase Open Watcom Public License, see its header).

Tools
-----
- `tools/le.py GLOAD.EXE` Loads the LE exe at its bases and reads its fixups. Prints the objects
- `tools/funcs.py GLOAD.EXE` Finds every function by following calls, fixups and switch tables
- `tools/view.py GLOAD.EXE ADDR...` Disassembly of original functions, with names from `syms.txt` and strings. `--grep TEXT` finds functions
- `tools/match.py GLOAD.EXE MODULE.OBJ [function...] [-v]` Compares our compiled functions with the original. Relocated bytes are skipped. `-v` shows an instruction diff
- `tools/omf.py` Reads Watcom OMF objects

`syms.txt` has the address and name of every known function.

Compiler
--------
The game was built with WATCOM C/C++ 10.0a, as C++: `wpp386 -5r -s -oxat -zp4`.
- The run-time library linked into GLOAD.EXE is 10.0a's, with the A-level patch modules (grownear, timeutil, sigsy, cstrt386).
- `wpp386`, not `wcc386`: `if (SoundInstalled == FALSE)` is `xor eax, eax / mov al, [x] / test eax, eax` in the exe; wcc386 makes `cmp byte ptr [x], 0`.
- `-5r` shows in read-modify-writes done through a register.
- `-oxate` or `-oe=N` inline more and match fewer functions. With `-oe` above 20, 10.0a hangs on zoop.c.

The sources stay C that is also valid C++ (casts on `malloc`), so the port builds them as C and `tools/build.sh` as C++.
`match.py` reads Watcom's C++ names (`W?name$n(...)`). A branch to another function counts as matching when it goes to the same function.

Open Watcom 2.0 gets close but differs in register use and instruction choice in many places, so the byte match needs the real 10.0a.

Calling conventions seen in the exe:
- Game functions: Watcom register calling, arguments in EAX, EDX, EBX, ECX, callee saves what it uses
- AIL functions: `cdecl`, and the caller saves EBX too (10.0's cdecl modifies EAX, EBX, ECX, EDX)
- The timer callback `tfunc` is `cdecl`

Progress
--------
Byte-identical functions with WATCOM 10.0a (`tools/build.sh src/FILE.c`):

| Module      | Matching |
|-------------|----------|
| zoop.c      | 129 / 133 |
| front.c     | 46 / 53  |
| gfxsound.c  | 22 / 24  |
| **total**   | **197 / 210** |

What is left:
- register choice in PANELUpdate, CreateEnemy and GControlPlayer (MonitorWalking only jumps into CreateEnemy's epilogue)
- PCXImageLoad (stack slots) and GFXLoad in gfxsound.c, and in front.c LogoPlace (LogoMove only jumps into its epilogue), PalGroupFlash, AudioScreen, FONTPrint, FONTPrintNoSpace and EnterName

Notes from the matching so far:
- 10.0a with `-oxat` inlines no ordinary function. Where the exe has one function's body inside another (ScoreTrack, KillsTrack and LevelsTrack in PANELUpdate,
  GRAPHICUpdate in GMorphPal, PCXImageReadLine in PCXImageReadImage), the body is written out by hand, with a comment. Those files may have been built with `-oe`.
- A bit test needs a cast on its result, `(UWORD)(x & 0x0f)`, to get the exe's `test reg, imm`.
- The exe has unused copies of RandLine, RandQuad and HZClock after main. Emitting them also stops later functions from jumping into earlier functions' epilogues.
  `(void)RandQuad; (void)RandLine; (void)HZClock;` in SelectLine makes 10.0a emit them; what the original source did is not known. `tools/omf.py` compares them as functions of their own.
- Locals get stack slots when their `{ }` block opens, in reverse order of first use, then sorted by size with an unstable sort.
  So the block a variable is declared in matters, as in ZOOP.OLD (`for (UWORD i = ...)`). Initialisers matter too; declaration order and names don't.
- Reusing a parameter as a loop counter, as in SoundPlay, changes which register it lives in.
- Watcom merges identical function endings across functions, so a change in one function can move another's jumps.
