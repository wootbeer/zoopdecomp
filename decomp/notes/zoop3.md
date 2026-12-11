zoop3: 0x15000-0x17464
======================

The range starts at ScoreFly (0x1512c). SetStar, Bonus5000 and Bonus10000 start below 0x15000 (Bonus10000 is 0x14fc8), so they belong to the previous part.
`build.sh` cannot use its default sizes in this range. Three functions are reached only by tail jumps (DoSingleBonus, DoBlowUpBonus, DoAddTarget), and funcs.py folds each of them into its caller. So `zoop3.syms` gives an explicit size for every entry.

OW2 match: for every function I checked the calls in order, the global and field references, the constants and the compare signedness against the original by hand, with a call/reference diff script. Except where noted, every "close" row below differs only in OW2 code generation: OW2 merges adjacent word stores into dword stores, uses movzx/`cmp mem,imm`, lays out loops in a different order, and has a different prologue.

| addr | name | purpose | OW2 |
|---|---|---|---|
| 1512c | ScoreFly | flying "100xN" score sprite | close: codegen |
| 151f4 | CheckPause | pause key (Key_Pause or P), never in net games | close: codegen |
| 1522c | Event_Pause | pause screen | close: codegen |
| 1552c | ExplodeBomb1 | area bomb (BoxCol inlined) | close: OW2 does not inline BoxCol (see below) |
| 15704 | ExplodeBomb2 | line bomb, one enemy | close: codegen |
| 15814 | ExplodeBomb3 | color bomb, quadrant | close: codegen |
| 15968 | AddBlockToLine | put one enemy at the outer end of a line | close: codegen |
| 15ad8 | NETShowReceived | 2x2 icon of a received attack | close: codegen |
| 15c84 | AddBlock | net attack: add enemies (RandQuad/RandLine inlined) | close: OW2 does not inline RandQuad |
| 15ee0 | Event_AddBlock | | close: codegen |
| 15f04 | RemoveStrobe | **new**: remove the strobing new enemy (was inline in ZOOP.OLD's DoSingleBonus) | close: codegen |
| 15f60 | SpringSetup | | close: codegen |
| 15f8c | DoSingleBonus | spring bonus: clear the screen | close: codegen |
| 16424 | NETMergeTargets | net bonus step 0 | close: codegen |
| 16678 | NETChooseType | net bonus step 1 | close: codegen |
| 167b4 | NETChooseSend | net bonus step 2 | close: codegen |
| 169c4 | NETSendArrows | | close: codegen |
| 16ab8 | NETReceiveArrows | | close: codegen |
| 16bac | NETSendToPlayer | net bonus step 3 | close: codegen |
| 16c10 | DoNetBonus | switch on NETSEQUENCE; its jump table is at 0x16bfc, just before it | close: codegen |
| 16c68 | DoBlowUpBonus | net attack: clear the screen | close: codegen |
| 17034 | DoAddTarget | net: spring arrives in the panel | close: codegen |
| 17230 | Event_BlowUp | | OK |
| 17240 | Event_AddTarget | | close: codegen |
| 17250 | Event_Bonus | 10.0 jumps into DoNetBonus after its push ebx/edx prologue; C cannot express that | close: codegen |
| 17270 | DoSpeedUp | | close: codegen (OW2 inlines it into Event_SpeedUp too) |
| 1728c | Event_SpeedUp | | close: codegen |
| 172ec | BonusRegister | spring collected | close: codegen |

0x17454 is not a function. It is the 4-entry switch table of GPlayerCollision (0x17464, next part).

Differences from ZOOP.OLD that the machine code shows
-----------------------------------------------------
- Event_Pause:
  - walks at most 16 frames (`i<16 && WalkLine != -1`);
  - waits for flying sprites (the DoFly loop) before it shows PAUSED;
  - keeps the priorities in a static table at 0x13b3d8, where ZOOP.OLD used `new`/`delete`.
- CheckPause also accepts KEY[K_PAUSE] (P), as well as KEY[Key_Pause].
- DoSingleBonus:
  - calls RemoveStrobe() where ZOOP.OLD had the inline block, and that block now does SPRITENewAnim(NEWspr,1,0) instead of clearing the sprite. It also skips the removal when `GameMode==CONTINUE && LineState==WILL_KILL`;
  - plays SoundPlay(37);
  - no longer clears `GSprite[0].animtog`;
  - selects `id<EXPLODE || id==BONUSB`, as DoBlowUpBonus does.
- DoBlowUpBonus no longer clears `GSprite[0].animtog`.
- The r1/r2 random loops are do-while: the original has one rand() call per loop.
- RandQuad, RandLine and BoxCol were C++ `inline` in ZOOP.OLD. Here they are `static __inline` in this file, and 10.0 must expand them. OW2 with -oxat does not expand RandQuad or BoxCol. RandQuad/RandLine are defined in the previous part's range of ZOOP.OLD, so the merged file needs only one copy.

Globals and names to fix in zoop.h
----------------------------------
- **SPRITE.line (+0x0a) should be UWORD, not WORD.** The shipped code zero-extends it everywhere: `e->line==HoldLine` in ExplodeBomb1/2/3 (0x15656, 0x157e2, 0x1592f), `s->line>0` in 0x13a16 and `GLine[s->line-1]` in 0x1331f. This changes behaviour. With UWORD, a sprite with line -1 never matches HoldLine == -1. With WORD as zoop.h has it now, it does match. My C is written as ZOOP.OLD wrote it, so it compiles the way the original did once the field is UWORD.
- 0x13b3d8 `g_13b3d8` → `PriSave`, UWORD[NUMSPRITES]. It saves sprite priorities in Event_Pause, which stores and reloads `pri` (UWORD) in it.
- The sprite ids (zoopspr.h) are defined at the top of zoop3.c and should move to zoop.h. Each value is checked: BOMB1 8, BOMB2 9, BOMB3 10, EXPLODE 11, TRAIL 17, DIGIT0 20, DIGIT9 29, SCORE100 30, BONUSB 38, BONUSO 39, PAUSED 40, LIGHTBEAM 41, NETCROSS 50, NETCROSSFLASH 53, NETFONT 56. The SPRITE.dline values are also there: SPRLINE 1, SPRLINEKILL 2.
- Prototypes declared for other ranges, at the addresses in the file: SetPauseTime, ModifyGameClock, WaitTimer, GMorphPal, SPRITEGetFree, SPRITENewAnim, WorkoutLine, NET_Update, GRAPHICUpdate, PANELUpdate, FindLineCount, MonitorWalking, FirstOnLine, GControlPlayer.

Bugs kept
---------
- AddBlock: the search starts at `j=l+1` without masking, so when l==15 it reads GLine[16], one past the end of the array.
- DoSingleBonus/DoBlowUpBonus: the score-digit wait only looks at Score[6].
- Event_Pause: the `while(GPlayerMode!=INMIDDLE)` loop is dead code. It is not a bug, just kept.

PORT spots
----------
- CheckPause reads KEY[] (keyboard state from the int 9 handler).
- Event_Pause busy-waits on CheckPause() (keyboard) and on WaitTimer() (TimerCount).
