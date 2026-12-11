zoop4: 0x17464-0x19900
======================

20 functions. All compile with build.sh. None is byte-identical under OW2. For every function I compared the instruction diff and the call sequence (calls, arguments, stores, constants, branch conditions) with the original. The remaining differences come from the compiler: register choice, memory operands, block order, and OW2 merging identical switch-case tails (so the original has 4 CheckCollision/SPRITEAnim calls where ours has 1).

The view.py function list has errors in this range. 0x17b48 and 0x18004-0x18054 are switch jump tables, not functions: 0x17b48 belongs to JoystickResponse, and 0x18004 to GControlPlayer, which has 6 tables. funcs.py misses four functions that have no direct callers: MOUSEHide 0x17d60, ScoreTrack 0x18ef4, KillsTrack 0x190b0 and LevelsTrack 0x19234. So zoop4.syms gives an explicit size for each function (code only, no alignment nops).

| addr | name | purpose | OW2 |
|---|---|---|---|
| 17464 | GPlayerCollision | player shot hits: colour swap, bombs, kills, line bonus | close: regalloc/layout; OW2 merges the 4 CheckCollision calls |
| 17b58 | JoystickResponse | joystick to direction/fire | close: regalloc (JoyLastMov is kept in a register and stored at every exit, same in both) |
| 17d60 | MOUSEHide | int 33h fn 2. Not called | close: regalloc |
| 17d94 | MOUSEReset | int 33h fn 0, TRUE if a driver is present | close: regalloc |
| 17dd0 | MOUSEGet | int 33h fn 3 + fn 0Bh | close: regalloc |
| 17e38 | MouseResponse | mouse to direction/fire | close: regalloc |
| 17edc | KeyboardResponse | redefinable keys (Key_*) | close: regalloc |
| 17f60 | PlayerResponse | arrow keys/Ctrl first, then AuxInput device | close: regalloc |
| 18064 | GControlPlayer | main player movement/firing/light beam | close: regalloc/layout, tail merging |
| 18a60 | WinPlayer | lets the shot finish before the level ends | close: loop layout |
| 18aa0 | KillPlayer | player death animation | close: regalloc/layout |
| 18e44 | PadLeadingZeros | pads a number string with zeros to l digits | close: regalloc |
| 18ef4 | ScoreTrack | rolling score digits | close: regalloc/layout |
| 190b0 | KillsTrack | kills digits | close: regalloc/layout |
| 19234 | LevelsTrack | level digits (its early returns jump into KillsTrack's epilogue: Watcom 10 shares epilogues across functions) | close |
| 1937c | ScoreSetup | creates score/kills/level digit sprites | close: regalloc |
| 1957c | NetSpriteSetup | 20 network name letter sprites (also jumps into KillPlayer's epilogue) | close |
| 1962c | PlayerSetup | player sprite at map centre | close: store order |
| 196a0 | SetLevel | per-level state, background, strobe colours, music | close: regalloc |
| 19860 | CreateEnemyLeadIn | pre-spawned enemies at level start | close: regalloc |

How the shipped code differs from ZOOP.OLD
------------------------------------------
- GPlayerCollision: the colour swap, the bomb handling and the final SPRITENewAnim run only when `GSprite[cl].clag == 0`. In ZOOP.OLD only the swap was conditional.
- GControlPlayer (INMIDDLE, on fire): after `FireWait=8` the shipped code calls GPlayerCollision() straight away. If it hits, the player stops, `Accum=1`, `GSprite[cl].clag=8`, `GPlayerRunLine=-1`, the mode goes back to INMIDDLE, and the player turns round (same facing switch as RUNTO). The constant 8 is inferred: the code stores the register that holds FireWait's 8.
- KillPlayer: `MusicEnd(); SoundPlay(38);` added before the first `SoundPlay(10)`.
- MouseResponse: the whole body is inside `if (MouseFound)`.
- SetLevel: the music comes from the table LevelMusic[] indexed by `newlevel-1` *before* the clamp to 9, with `while (tune > 5) tune -= 6;`. ZOOP.OLD used a switch.

Declared in my "not in zoop.h" block (should move to zoop.h)
-------------------------------------------------------------
- Sprite ids (zoopspr.h), values from the code: COLOR4 3, PCOLOR1 4, PCOLOR4 7, BOMB1 8, BOMB2 9, BOMB3 10, EXPLODE 11, COLORHIT1 12, DIGIT0 20, BONUSB 38, LIGHTBEAM 41, NETFONT 56. SPRLINE 1 (SPRITE.dline).
- Prototypes from other ranges, all ZOOP.OLD names with types that match how the arguments are loaded: GMorphPal 113dc, SPRITEGetFree 119dc, SPRITEAnim 11a0c, SPRITENewAnim 11a90, WorkoutLine 11b08, GRAPHICUpdate 12870, GRAPHICUpdateNotVisible 128d4, PANELUpdate 128f0, FindLineCount 139bc, CreateEnemy 13d20, MonitorWalking 14270, NewEnemy 14310, NewInstantEnemy 14374, EnemyAppear 143dc, CheckCollision(UWORD,WORD,WORD) 148d4, SetStar 14dcc, Bonus5000 14e64, Bonus10000 14fc8, ScoreFly(WORD,WORD) 1512c, ExplodeBomb1(WORD,WORD) 1552c, ExplodeBomb2(WORD) 15704, ExplodeBomb3(WORD q,WORD id) 15814, BonusRegister(UWORD,UWORD) 172ec.
- `<i86.h>` (union REGS, int386) under `__WATCOMC__`. The #else branch has a minimal REGS and an int386 prototype for the port. zoop.h may want this centrally.
- No new globals. I used zoop.h names throughout, including MouseFound and LevelMusic.

Uncertain / bugs kept
---------------------
- GPlayerCollision: `cl` is uninitialised if GPlayerFacing > 3 (`// BUG:`).
- PadLeadingZeros: terminates at `tmpb[len]`, not `tmpb[l]`, so uninitialised stack follows the digits. Harmless because callers only read the first l chars and the buffer is big enough, but a port with stack checking may flag it (`// BUG:`).
- MouseResponse: MOUSE_BUTTON_LEFT is 0xfffd, so the test is "any button except right". Kept, marked BUG.
- The clag value 8 in the GControlPlayer bounce (see above).
- `itoa` is Watcom-only. The port needs one.

PORT: spots
-----------
- MOUSEHide / MOUSEReset / MOUSEGet: int 33h (DOS mouse driver). MOUSEGet reads motion counters (mickeys since the last call) and button bits.
- JoystickResponse reads Joy (filled by JOYRead in tfunc): needs a modern joystick backend.
- KeyboardResponse / PlayerResponse read KEY[] (int 9 handler).
- SetLevel: file path "gfx\\" + BackImage.
- KillPlayer `while (s->dline != NOLINE)` and the other loops depend on PANELUpdate/GRAPHICUpdate pacing the frame (no busy-wait in this range itself).
