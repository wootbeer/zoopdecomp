# zoop5: 0x19900-0x1b988

The range starts at VertCopy (0x19900), not RectGrow: VertCopy, HorzCopy and THorzCopy are in it.
0x1a8c8 is not a function: it is the 4-entry jump table of the `switch` in Net_Check_Message (Watcom puts it in front of the function).
0x1b988 onwards is the gfxcomp8 asm, so main is the last function.

OW2 never matches byte for byte here (10.0 register allocation, OW2 tail-jumps to `exit`, moves cold blocks out of line, and inlines SetAdjustables into main).
I checked every function three ways: the calls (same multiset, and the same order apart from OW2's block layout), the globals referenced, and the compare/test constants. All three agree, except for the differences explained under each function.

| addr | name | purpose | OW2 |
|---|---|---|---|
| 19900 | VertCopy | copy left/right rectangle edges buf2->buf1, mark tiles | close: regalloc only |
| 19a38 | HorzCopy | copy top/bottom edges buf2->buf1, mark tiles | close: regalloc only |
| 19b88 | THorzCopy | copy one span (circle wipe) | close: regalloc only |
| 19c7c | RectGrow | new-level rectangle wipe of the play area | close: regalloc/stack layout |
| 1a09c | RectGrowFullScreen | full-screen rectangle wipe (5 callers, front end too) | close: regalloc |
| 1a2b8 | ShuffleOff | level play: push each line off screen | close: regalloc, block order |
| 1a558 | NextLevelSequence | end of level and set-up of the next | close: regalloc, block order |
| 1a8d8 | Net_Check_Message | handle a network event A/B/C/D | close: block order |
| 1a9a4 | PrepareToPlay | per-game set-up, wipe in | close: block order |
| 1aa9c | SetAdjustables | player speed / detail | close: 10.0 loads constants into registers |
| 1aac4 | CreateCircleTable | circle edge table for the wipe | close: regalloc |
| 1ac64 | LoseSequence | game-over circle wipe and key wait | close: regalloc |
| 1aec4 | WinSequence | net win circle wipe and key wait | close: regalloc |
| 1b0a0 | SetupJoystick | joystick centre | close: movzx vs xor/mov |
| 1b0d8 | Zoop | title, game loop, game over, hiscores | close: regalloc, block order |
| 1b524 | main | start-up and shut-down | close: OW2 inlines SetAdjustables, jmp exit |

## Differences from ZOOP.OLD (taken from the machine code)
- ShuffleOff: adds `if(GLine[Cline].count>0) SoundPlay(40);` before each line's loop. It compares `s->line` zero-extended, so SPRITE.line is UWORD in the shipped struct here. I wrote `(UWORD)s->line`, because zoop.h has WORD.
- NextLevelSequence: the first test is now `if(GameMode==CONTINUE && LineState==BEING_BUILT) return;`. `FireEnableStatus=FALSE` is set *before* `if(GPlayerMode!=INMIDDLE) return;`. The level >= 10 continuous-play path now plays SoundPlay(1) and calls RemoveStrobe(). There is a new wait for a walking line (at most 16 frames), then `AppearCount=0; EnemyAppear();`. The inline "remove strobe" block became the call RemoveStrobe() (0x15f04), followed by PANELUpdate/GRAPHICUpdate, before SoundPlay(1). SoundPlay(35) is added before RectGrow. In the non-destructive else branch the stores now go oldx, oldy, update, forcedupdate. The StrobeR1 bug in the second SPal is kept.
- PrepareToPlay: SoundPlay(35) is added before RectGrow.
- Zoop: no cheat keys and no KRepeat. Slow stays 0, and its WaitTimer loop is still compiled in. Two new statements: `g_491f4=FALSE` at game start, and `if(g_491f8 != TimerCount) g_491f4=TRUE;` at the end of each loop pass.
- main: `MouseFound = MOUSEReset()`. The printf texts differ slightly (one leading `\n`, and `\n\n` after "Copyright"). There is no NETInit, NETSetLookWait, NETPlayerInit or NETFinish: the code just sets `NET_Installed=FALSE`. Six more SoundLoads were added (sfx44, 45, 46, 49, 43, 48 = sounds 35-40; this is why SoundPlay(35) and SoundPlay(40) are now used). BootUp is called after MusicPlay(28).
- main: EDX = 256 at the MusicPlay(28) call is SetForFadeOut's second argument, loaded early (10.0 keeps it across calls). It is not a MusicPlay argument. I wrote `MusicPlay(28)` with a comment.

## Names / globals to reconcile
| addr | proposed name | type | why |
|---|---|---|---|
| 0x491f4 | FrameLate (now g_491f4) | BOOL | set when TimerCount moved during a frame; GRAPHICUpdate then skips its WaitTimer once |
| 0x491f8 | FrameTimer (now g_491f8) | DWORD | GRAPHICUpdate stores TimerCount here each frame |
| SPRITE.line | UWORD instead of WORD? | | ShuffleOff reads it zero-extended; check other ranges before changing it |
| KEY[] | should be volatile for the port | | `while(KEY[x]);` busy-waits; OW2/10.0 reload it, but GCC will not |

Defined locally in the not-in-zoop.h block, which could move to zoop.h:
- sprite ids COLOR1=0, COLOR4=3, BOMB1=8, BOMB3=10, EXPLODE=11, STROBE=16, LINEBONUS=19, BONUSB=38, LIGHTBEAM=41 (values from the code; names from ZOOP.OLD)
- K_RETURN (= K_ENTER)
- NET_LOG_PLAYER=2
- a `delay()` prototype (from i86.h under Watcom)

Prototypes for functions in other ranges (name/address):
- palette and timer: MemAvail 10d08, TimerSetup 10de4, TimerKill 10e20, WaitTimer 10e38, StartGameClock 10e50, GetGameClock 10e88, FormatTime 10ea8, SPal 10f8c, BlackPal 10ff8, SetPal 1105c, SetForFadeOut 110fc, MorphPal 113a4, Copy2SvgaArea 11650
- map, sprites and drawing: MAPUpdateSetup 116d0, SPRITEResetAll 11980, SPRITENewAnim 11a90, SPRITEPrepare 11d08, BACKMapRefresh 123d8, SPRITEUpdateBuffer2 12548 (deduced: it is the only function between BACKMapRefresh and MAPRefresh, and RectGrow calls it where ZOOP.OLD calls SPRITEUpdateBuffer2), MAPRefresh 126f8, NET_Update 12848, GRAPHICUpdate 12870, PANELUpdate 128f0, GSetup 12e60
- network and lines: Net_Refresh_Names 13244, Net_Check_Won 132b4, FindLineCount 139bc
- enemies and game state: CreateEnemy 13d20, MonitorWalking 14270, NewEnemy 14310, EnemyAppear 143dc, LastOnLine 1473c, GCheckGameOver 14af0, CheckPause 151f4, Event_Pause 1522c, Event_AddBlock 15ee0
- **RemoveStrobe 15f04** (new, descriptive name: the remove-strobe block of ZOOP.OLD's NextLevelSequence)
- SpringSetup 15f60, NETReceiveArrows 16ab8, Event_BlowUp 17230, Event_AddTarget 17240, Event_Bonus 17250, Event_SpeedUp 1728c, MOUSEReset 17d94
- player and level set-up: GControlPlayer 18064, WinPlayer 18a60, KillPlayer 18aa0, ScoreSetup 1937c, NetSpriteSetup 1957c, PlayerSetup 1962c, SetLevel 196a0, CreateEnemyLeadIn 19860
- front end: BootUp 1f5c8, ReadConfig 20988, TitleSequence 21634, HiScoreSequence 22710

## Uncertain
- In Zoop, `Win` is uninitialised if ESC is already down before the first loop pass. This is the same in ZOOP.OLD, and I marked it `// BUG:`.
- I wrote the WalkLine wait in NextLevelSequence as `for(i<16){...; if(WalkLine==-1) break;}`, which matches the block order. It sits inside an outer `if(WalkLine!=-1)`.

## PORT: spots
- WaitTimer in RectGrow, RectGrowFullScreen, LoseSequence, WinSequence and the Zoop loop (frame pacing on TimerCount)
- `while(KEY[..]);` busy-waits in LoseSequence/WinSequence; ESC ends the Zoop loop
- JOYRead (port 0x201) in SetupJoystick
- file paths: gfx\endscr.imx, gfx\lose.imx, gfx\win.imx, univbe.drv, gfx\zoop.out, sfx\*.xmi
- main: delay(60), UV_install/UV_exit (UniVBE), the Svga calls (VESA), TimerSetup (AIL timer), KEYSetup/KEYReset (int 9)
