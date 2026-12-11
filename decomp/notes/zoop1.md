# zoop1: main module 0x10d08-0x12e14

All functions in the range follow ZOOP.OLD, with the shipped changes noted below. OW2 results come from `ZOOP_SYMS=src/parts/zoop1.syms tools/build.sh src/parts/zoop1.c -v`. Every function marked "close" has the same calls, constants, field offsets and branch conditions as the original. The differences are only register choice, OW2 using memory operands, movzx in place of xor+mov, and store scheduling. I checked each one against the disassembly by hand.

| addr | name | purpose | OW2 |
|---|---|---|---|
| 10d08 | MemAvail | DPMI 0500h into MemInfo, MemFree = "nnnK" | close: FP_SEG via `mov edx,ds`, store order |
| 10db0 | tfunc | 60 Hz timer callback (cdecl) | close: NET_Player_Count via register |
| 10de4 | TimerSetup | | close: register |
| 10e20 | TimerKill | | close |
| 10e38 | WaitTimer | spin until next tick | OK |
| 10e50 | StartGameClock | | OK |
| 10e5c | SetPauseTime | | OK |
| 10e68 | ModifyGameClock | | close: memory operand |
| 10e88 | GetGameClock | seconds of game time | close |
| 10ea8 | FormatTime | seconds to "h:mm:ss" | close |
| 10f8c | SPal | one DAC colour + GPalette | close |
| 10ff8 | BlackPal | | close |
| 1105c | SetPal | whole palette, retrace waits | close |
| 110fc | SetForFadeOut | zero APalette range | close (OW2 merges the byte stores) |
| 11130 | CopyPal | | close |
| 11188 | FillPal | no callers, not in funcs.py output | close |
| 111dc | SetPalSeg | | close |
| 11280 | MorphPalStep | | close |
| 113a4 | MorphPal | | close |
| 113dc | GMorphPal | morph while redrawing | close: 10.0 inlined GRAPHICUpdate, NET_Update and BACKRefresh here; my C calls GRAPHICUpdate() as ZOOP.OLD does |
| 11600 | Copy2Svga | buffer to screen, 5 banks | close |
| 11650 | Copy2SvgaArea | same, last bank 24576 bytes | close |
| 116d0 | MAPUpdateSetup | MAPUpdate/Yoffset/Moffset/bankstart | close |
| 118e4 | MAPResetEdge | | close |
| 11980 | SPRITEResetAll | | close |
| 119dc | SPRITEGetFree | | close |
| 11a0c | SPRITEAnim | | close |
| 11a90 | SPRITENewAnim | | close |
| 11b08 | WorkoutLine | | close |
| 11bd0 | SpriteLine | its switch table is at 0x11bc0 (data, not a function) | close |
| 11d08 | SPRITEPrepare | | close: see animpos below |
| 1235c | BACKRefresh | | close (10.0 shares SPRITEPrepare's epilogue) |
| 123d8 | BACKMapRefresh | | close (epilogue shared with SPRITEGetFree 0x11a08) |
| 128dc | SPRITEUpdate | entry at 128dc, body at 0x12415-0x12547 | close (layout) |
| 12548 | SPRITEUpdateBuffer2 | | close |
| 12688 | FONTImprint | body only: no entry of its own. FONTUpdate (0x12e14, next part) pushes and jumps to 0x1268c | close (layout) |
| 126f8 | MAPRefresh | | close |
| 12848 | NET_Update | | close |
| 12870 | GRAPHICUpdate | new: skip-wait flag and frame time | close |
| 128b0 | GRAPHICUpdateNoVr | no callers; jumps into SPRITEUpdate's body | close |
| 128d4 | GRAPHICUpdateNotVisible | falls through into SPRITEUpdate | OK |
| 128f0 | PANELUpdate | ScoreTrack+KillsTrack+LevelsTrack, all inlined by 10.0 | close: structure only (ours calls 3 statics) |

OW2: 4 identical (WaitTimer, StartGameClock, SetPauseTime, GRAPHICUpdateNotVisible). The others are close as described.

## Score helpers (merge issue)
`PadLeadingZeros`, `ScoreTrack`, `KillsTrack` and `LevelsTrack` have no code of their own in the exe. 10.0 inlined them into PANELUpdate. PadLeadingZeros is also inlined into ScoreSetup at 0x18e4e, which uses the same "0000000000" string at 0x40035. I defined the three Track functions `static` and put them just before PANELUpdate. `PadLeadingZeros` is non-static so the ScoreSetup worker can use it. Make sure only one part defines it. In ZOOP.OLD all four come after the setup functions (line ~4972).

## Shipped vs ZOOP.OLD
- GRAPHICUpdate is new at the top: `if(g_491f4) g_491f4=FALSE; else WaitTimer(); g_491f8=TimerCount;`. The main loop 0x1b0d8 sets g_491f4 when `g_491f8 != TimerCount` after a frame, i.e. the frame overran a tick.
- MemAvail: ZOOP.OLD's unused locals `bitinfo` and `tmp` are gone (the frame is just regs and sregs).
- Everything else matches ZOOP.OLD.

## Globals / names
| addr | proposed name | type | why |
|---|---|---|---|
| 491f4 | SkipWait (now g_491f4) | BOOL | GRAPHICUpdate skips WaitTimer once when set |
| 491f8 | FrameTime (now g_491f8) | DWORD (UDWORD) | TimerCount at the start of the frame |
| - | DIGIT0 = 20 | #define | zoopspr.h sprite id of digit 0 (`add edx,0x14`) |
| - | SPRLINEKILL = 2 | #define | SPRITE.dline value that kills the sprite at the line end |

The two #defines are in my "not in zoop.h yet" block. They should move to zoop.h.

SPRITE.animpos (+0x18) is declared UWORD, but SPRITEPrepare indexes `GANM[anim][animpos]` with a sign-extending load (`mov esi,[edx+0x16]; sar esi,16`). So it was WORD in the original source. I left the header alone. Only values ≥ 0x8000 would behave differently, and they never happen.

## Bugs kept
- GMorphPal: `p` is not reset each pass. It is harmless because only its low byte reaches the DAC and each pass covers 256 colours.
- PadLeadingZeros: terminates at `tmpb[len]`, not after the `l` digits. The bytes between are stack garbage, but callers read only the first `l` characters.

## PORT: spots
- tfunc: AIL timer callback at 60 Hz. JOYRead reads joystick port 0x201.
- TimerSetup/TimerKill: AIL timer API.
- WaitTimer: busy-waits on TimerCount. MorphPal and every GRAPHICUpdate reach it.
- MemAvail: DPMI int 31h/0500h (int386x). Compiled only under `__WATCOMC__`, otherwise MemInfo is left as is.
- SPal, BlackPal, SetPal, SetPalSeg, MorphPalStep, GMorphPal: PalDac writes VGA DAC ports 0x3c8/0x3c9. `inp(0x3da)` retrace busy-waits in SetPal, SetPalSeg and MorphPalStep.
- Copy2Svga, Copy2SvgaArea: memcpy to the 0xa0000 window plus SvgaSetBank.
- MAPUpdateSetup: start1/start2 are 0xa0000 window addresses. MAPRefresh blits to them per bank.
- The port must provide `inp`, `itoa` and `ltoa` (Watcom CRT). Under GCC these are the only implicit declarations.
