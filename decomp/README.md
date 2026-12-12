Decomp
======

The aim is source in `src/` that compiles with Watcom C/C++ 10.0a to the same bytes as the game code in the original GLOAD.EXE.  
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
The game was built with WATCOM C/C++ **10.0a** (the CD's compiler is "10.0 level a"; the September 1994 A-level patches are already applied).
The library code linked into GLOAD.EXE is the 10.0a run-time library, A-level modules (grownear, timeutil, sigsy, cstrt386) included,
and 10.0a compiles the game's functions with the instruction scheduling the exe has, which the earlier "10.0 Limited Availability" CD (code generator 10.0beta1) did not.  
The game was compiled as C++, with `wpp386 -5r -s -oxat -zp4`. `-oxate` and `-oe=N` change which calls are expanded inline and match fewer functions; with `-oe` above 20, 10.0a hangs on zoop.c.
The giveaway is byte tests: `if (SoundInstalled == FALSE)` is `cmp byte ptr [x], 0` from wcc386 but `xor eax, eax / mov al, [x] / test eax, eax` from wpp386, which is what the exe has.
`-5r` (Pentium scheduling) shows in read-modify-writes done through a register.
`-oe` (inline user functions) shows in a quirk of 10.0: a call that comes before the callee's definition in the file is expanded inline,
the definition is then compiled as a normal function and later calls call it. So PANELUpdate has ScoreTrack, KillsTrack and LevelsTrack expanded
while copies of them sit further on, and the source keeps the original function order for that to happen.
Functions with no copy in the exe (BoxCol, RandQuad, RandLine) were `inline` and are `static INLINE` here.
The sources stay C that is also valid C++ (casts on `malloc`, no C-only constructs), so the port builds as C and `tools/build.sh` builds them as C++.
`match.py` reads Watcom's C++ names (`W?name$n(...)`), and branches to other functions count as matching when they go to the same function, since those addresses depend on the sizes of everything in between.


Open Watcom 2.0 is a descendant and gets close (a few functions match already), but its register allocation and instruction choice differ in many places:
it uses memory operands where 10.0 loads to a register first (`sub [GameClock], eax`), and it saves fewer registers around calls.
So the byte match needs the real 10.0 compiler.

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
- With `-oxat`, 10.0a expands no ordinary function inline. Where the exe has a function's body inside another (ScoreTrack, KillsTrack and LevelsTrack in PANELUpdate,
  GRAPHICUpdate in GMorphPal, PCXImageReadLine in PCXImageReadImage) the body is written out by hand, with a comment. The original may have been built with `-oe` for those files.
- A bit test needs a cast on its result, `(UWORD)(x & 0x0f)`, to get the exe's `test reg, imm` instead of `and` plus a zero extension.
- The exe has unused out-of-line copies of RandLine, RandQuad and HZClock after main. Emitting them (COMDATs) also empties the code generator's peephole queue,
  which stops later functions from jumping into earlier functions' epilogues. `(void)RandQuad; (void)RandLine; (void)HZClock;` in SelectLine makes 10.0a emit them;
  the original's construct is not known. `tools/omf.py` reads COMDATs and compares them as functions of their own.
- Locals are given stack slots when their enclosing `{ }` block opens, in reverse order of first use, and then sorted by size with an unstable sort.
  So the one lever on slot order is which block a variable is declared in: many functions matched once a local moved into an inner block, as ZOOP.OLD often does (`for (UWORD i = ...)`, `{ UWORD ex = e->x, ey = e->y; ... }`).
- Reusing a parameter as a loop counter, as the original does in SoundPlay, changes which register it lives in.
- Initialisers matter, declaration order and names do not: `int x = 0;` versus a later `x = 0;` changes when the code generator first sees x, and with it registers and stack slots.
- Stack slots and register choice come out of unstable sorts in the code generator (as in Open Watcom's), so they shift only when the set of temporaries changes.
- Watcom merges identical function tails across functions, so a change in one function can move another's `ret` jumps.

