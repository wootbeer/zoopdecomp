zoop2 (0x12e14-0x15000)
=======================

24 functions, all decompiled, none TODO. Under OW2 none is byte-identical. All are "close": the calls, their order and arguments, the stores and the constants were checked against the original by hand and with a call-sequence and constant comparison script. What remains is OW2 vs 10.0 codegen: OW2 uses `cmp word [mem],imm`, `imul x,0x54`, merged dword stores, and does not inline `static` RandQuad. 10.0 uses zero-extend-then-compare, `lea/shl` for *84, `mov eax,[x-2]; sar eax,16` for WORD globals, and inlines.

| addr | name | purpose | OW2 |
|---|---|---|---|
| 12e14 | FONTUpdate | MAPRefresh, SPRITEPrepare, BACKRefresh, FONTImprint | close: 10.0 inlined FONTImprint (see below) |
| 12e38 | GLineSetup | clear backcolor/count/wait of the 16 lines | close |
| 12e60 | GSetup | reset tiles, sprites, palettes, game state, events | close |
| 13088 | NetSetName | write 5 letters of a name into the network font sprites | close |
| 13244 | Net_Refresh_Names | refresh our name and the 3 other players' names | close (the `"     "` initialiser is in _DATA 0x427cc in 10.0) |
| 132b4 | Net_Check_Won | TRUE if we are the last network player | close (branch layout) |
| 132d8 | KillHarmless | explode a bomb/spring at the inner end of a full line | close |
| 13438 | MoveLine | sort the sprites on a line and set the joined ones walking | close (jump table at 0x13428) |
| 139bc | FindLineCount | per line sprite counts, BonusCount, line wait countdown | close |
| 13aa4 | FindNumBombs | count bombs | close |
| 13af0 | SelectLine | choose the quad/line for the next enemy | close (RandQuad not inlined by OW2) |
| 13c94 | CreateStrobe | strobe sprite where the next enemy appears | close |
| 13d20 | CreateEnemy | choose the next enemy's line, colour and movement | close (jump table at 0x13d10) |
| 14270 | MonitorWalking | stop sprites that finished walking | close |
| 14310 | NewEnemy | start the line moving when AppearCount < 16 | close |
| 14374 | NewInstantEnemy | the same, moving in one step | close |
| 143dc | EnemyAppear | create the enemy sprite chosen by CreateEnemy | close |
| 145ac | FirstOnLine | innermost sprite on a line | close (jump table at 0x1459c) |
| 1473c | LastOnLine | outermost sprite on a line | close (jump table at 0x1472c) |
| 148d4 | CheckCollision | player hit test against the innermost sprite of a line | close (jump table at 0x148c4) |
| 14af0 | GCheckGameOver | middle square breached; strobe the killer colour | close |
| 14dcc | SetStar | flying star sprite for the line bonus | close |
| 14e64 | Bonus5000 | 5000 bonus display | close |
| 14fc8 | Bonus10000 | 10000 bonus display | close |

How the shipped code differs from ZOOP.OLD
------------------------------------------
- KillHarmless: new early return unless the sprite's line is full (count >= 5 top/bottom, 8 left/right).
- CreateEnemy: the `//test` block (`rcolor = BOMB1` half the time) is gone, and HoldBack for a full line is 90, not 64.
- EnemyAppear: the strobe sprite is no longer cleared. It gets `SPRITENewAnim(NEWspr,1,0)` (its closing animation).
- GCheckGameOver: the strobe warning plays sound 39, not 5.
- FONTImprint has no stand-alone copy in the exe. Its loop body is at 0x12688, right after SPRITEUpdateBuffer2, in the previous worker's range. Its entry (push regs, `ebx=GSprite`, `ecx=0`, jmp 0x1268c) is at 0x12e24, inside FONTUpdate's bytes, reached by falling through after `call BACKRefresh`. I declared `void FONTImprint(void)` and call it. Whoever owns 0x12548-0x12e14 should keep the ZOOP.OLD FONTImprint body. It probably has to be `static`/inline next to FONTUpdate for a 10.0 match.
- Everything else matches ZOOP.OLD. RandQuad/RandLine were C++ `inline` and are `static` functions here.

Declared in my file (not in zoop.h)
-----------------------------------
Sprite ids (zoopspr.h), values from the code: COLOR4 3, PCOLOR1 4, BOMB1 8, BOMB2 9, BOMB3 10, EXPLODE 11, STROBE 16, TWINKLE 18, LINEBONUS 19, BONUSB 38, NETFONT 56. SPRITE.dline: SPRLINE 1. These belong in zoop.h; other workers will need them.

Prototypes of functions in other ranges: SPal 10f8c, SPRITEGetFree 119dc (returns UWORD), SPRITENewAnim 11a90, WorkoutLine 11b08, SPRITEPrepare 11d08, BACKRefresh 1235c, MAPRefresh 126f8, FONTImprint (see above).

zoop.h change proposed
----------------------
- `SPRITE.line` (+0x0a) should be **UWORD**, not WORD. The shipped code loads it zero-extended and then compares it signed (`s->line > 0` in FindLineCount 0x13a16, `GLine[s->line-1]` in 0x13323 and 0x14b26). A WORD field would be loaded with movsx or `sar 16`. Stores of -1 are just 0xffff. Until zoop.h changes, I cast `(UWORD)s->line` where it matters: FindLineCount, KillHarmless and GCheckGameOver. The casts become no-ops once the field is UWORD.

Uncertain
---------
- Sprite id names are taken from ZOOP.OLD use (e.g. `id > COLOR4 && id < EXPLODE`); the numbers are certain.
- Store order inside CreateStrobe/EnemyAppear/SetStar follows ZOOP.OLD; both compilers move the x/y stores later, so the source order is probably the old one.

BUGs kept (marked `// BUG:`)
---------------------------
- FindLineCount, FindNumBombs: the pointer starts at sprite 0 while i starts at 1, so sprites 0..198 are scanned and 199 never is.
- SelectLine: the fallback search compares `GLine[quadline].wait` instead of `GLine[i].wait` against minw.
- CheckCollision: `hit` is uninitialised if the line has a count but no sprite matches.
- GCheckGameOver: `if (LineState = WILL_KILL)` is an assignment (LineState always ends up BEING_BUILT), and the second SPal passes StrobeR1 for colour 2.

PORT: spots
-----------
None in this range. No port I/O, video memory, timer waits or DOS calls. GSetup sets `TimerCount = 0` (the timer interrupt counter) and FONTUpdate draws through MAPRefresh/BACKRefresh, which are in other ranges.
