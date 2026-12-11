Decomp
======

The aim is source in `src/` that compiles with Watcom C/C++ 10.0 to the same bytes as the game code in the original GLOAD.EXE.  
The libraries linked into it (Miles AIL 3.03, UniVBE's UVBELib, the Watcom C run-time) are not decompiled. The port replaces them.

Names come from ZOOP.OLD, an older copy of the main module's source left on the CD, where a function is in it. Others are descriptive.

Setup
-----
None of these are included, you need your own copies.
- `GLOAD.EXE` from the game, in this folder (or set `ZOOP_EXE`)
- `ZOOP.OLD` from the game CD, in this folder, for reference
- Watcom C/C++ 10.0 in `watcom/` (or set `WATCOM10`), for byte matching
- Open Watcom 2.0 (or set `WATCOM`), used until then to get close
- Python 3 with capstone (`pip install capstone`)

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
The run-time banner in the exe says WATCOM C/C++32 1988-1994, so 10.0.  
Open Watcom 2.0 is a descendant and gets close (a few functions match already), but its register allocation and instruction choice differ in many places:
it uses memory operands where 10.0 loads to a register first (`sub [GameClock], eax`), and it saves fewer registers around calls.
So the byte match needs the real 10.0 compiler.

Calling conventions seen in the exe:
- Game functions: Watcom register calling, arguments in EAX, EDX, EBX, ECX, callee saves what it uses
- AIL functions: `cdecl`, and the caller saves EBX too (10.0's cdecl modifies EAX, EBX, ECX, EDX)
- The timer callback `tfunc` is `cdecl`
