# Front end (0x1e5b0-0x23a13)

Decompiled in two halves; both are in `src/front.c`. The halves used
different names at first; the names here are the ones in the code.
The zoop.h placeholders (g_13c3ac and so on) have been replaced by the
names proposed below.

## front1: front end, first half (0x1e5b0-0x21104)

No source survives for this module; all names are descriptive.
Check used besides build.sh: for every function the called functions, the globals
(with offsets) and the immediate constants were compared with the original by script.
They are the same except where noted. The remaining byte differences are OW2 register
allocation, scheduling, block order, `rep` vs `repne` prefixes on inline memcpy, and
store merging.

## Functions

| addr | name | purpose | OW2 |
|---|---|---|---|
| 1e5b0 | LoadPalette | read a 768 byte .pal file (no NULL check) | OK |
| 1e5e4 | PalGroupInit | reset the 16 palette groups, MenuPal = MenuPal1, set the 3 palette pointers | close: store order/addressing |
| 1e66c | PalGroupNormal | group n of MenuPal from the normal palette | close: imul vs shl/sub |
| 1e6a4 | PalGroupLit | group n of MenuPal from the lit palette | close: same |
| 1e6dc | PalGroupPulse | group between lit and glow by phase | close: registers |
| 1e840 | PalGroupFlash | group lit, or fading from lit back to normal (Flash -4 per frame) | close: registers |
| 1ea58 | PalGroupCycle | per frame on menus: Pulse/Flash every group, advance PalPhase, SetPal(MenuPal) | close: block order |
| 1eb14 | MenuGraphicUpdate | MAPRefresh, SPRITEPrepare, BACKRefresh, SPRITEUpdate (no WaitTimer, no NET_Update) | OK |
| 1eb28 | LevelDialSetup | 9 level sprites (id 0x2b) round the dial | close: OW2 inlines MenuGraphicUpdate |
| 1ec34 | LevelDialNext | turn the dial (10 frames x 4 points), Level++ wraps 9->1 | close: `steps/2` folded by OW2 |
| 1edf0 | LevelDialPrev | the other way, Level-- wraps 1->9 | close: same |
| 1efd4 | LogoLetterPlace | place one letter's 32x32 blocks, hide those off screen | close: registers |
| 1f06c | LogoPlace | rebuild the Z,O,O,P sprites (ids 0x2c-0x2f, 11+4+4+5) | close: registers |
| 1f23c | LogoMove | move the letters, speed -0x4800 (x) / -0x6800 (y) per frame, min 0x4000, clamp at target | close: registers |
| 1f358 | ZoopLogo | zoopscr.imx, logo flies in 70 frames, sprite 40 (id 0x31) 150 frames, fade out | close: OW2 merges x/y stores |
| 1f5c8 | BootUp | copyrigh.imx (up to 1500 frames), viacom.imx, hookston.imx (100 each), ZoopLogo | close: registers |
| 1f7b8 | FillPalColor | fill a palette with one colour, SetPal | close |
| 1f7dc | FadeToColor | MorphPal(0,255,4) to one colour | close |
| 1f818 | AudioScreen | audio setup screen, saves zoop.set | close: the original inlines WriteConfig (shares its "wb"/"zoop.set" literals); OW2 calls it |
| 1ff84 | DifficultyShow | difficulty bars (groups 3-7) lit on the next cycle | close |
| 1fffc | DifficultyShowNow | the same, lit at once | close |
| 2007c | PlayModeScreen | level play / continuous play setup (level dial, difficulty) | close |
| 20474 | ShowControl | light the control type (colours 112 kbd, 113 joy, 114 mouse) | close |
| 205e4 | KeyFrame | scan code -> key sprite frame (0xff Pause -> 54, -1 none) | close |
| 20628 | ShowKeys | the 6 key sprites from Key_* | close |
| 206fc | KeyRedefine | assign the held key to row 1-6 unless used elsewhere | close (0x206e4 is its 6-entry jump table, not a function) |
| 20988 | ReadConfig | read zoop.set or set defaults | close |
| 20a6c | WriteConfig | write zoop.set | OK |
| 20b00 | KeyScreen | key setup screen | close |
| 20dcc | OptionsScreen | options screen | close |
| 210b8 | Options | options menu loop, WriteConfig at the end | close: switch layout |

## ZOOP.SET (12 bytes, ZOOPCONFIG, little endian)

| off | size | field | default (no file) |
|---|---|---|---|
| 0 | 4 | AuxInput: 0 joystick, 1 mouse, 2 keyboard | 2 |
| 4 | 1 | Key_Down scan code | 0x2c Z |
| 5 | 1 | Key_Up | 0x1e A |
| 6 | 1 | Key_Left | 0x33 , |
| 7 | 1 | Key_Right | 0x34 . |
| 8 | 1 | Key_Fire | 0x1d Ctrl |
| 9 | 1 | Key_Pause (0xff = the Pause key) | 0x19 P |
| 10 | 1 | SoundFx | 1 |
| 11 | 1 | SoundMusic | 1 |

Read by ReadConfig (main, AudioScreen, Options and 0x211fe), written by AudioScreen
on leaving and by Options on leaving. Values are not validated.

## Menu palette groups

Each menu screen loads NAME1.pal (normal), NAME2.pal (lit), NAME3.pal (glow) and an
image whose palette is divided into 16 groups of 16 colours. PALGROUP (8 bytes, 16 at
0x13cdf8): Pulse (selected item: pulses lit<->glow following PalPhase, the first 3
colours twice as fast, colour 15 fixed at glow), Lit (shown lit), Flash (level 0x7f..0,
fades lit -> normal by 4 per frame). Moving the cursor sets Pulse on the new item,
Flash = 0x7f on the old one, and PalPhase = 0xff (restart). PalPhase rises 0..127
then falls 255..128 at PulseStep[phase/4]*2 per frame.

Screen setup common to all menus: SPRITEResetAll, load the 3 palettes, buf2 = buf1,
buf3 = 0xfe, colour 0xfe = normal colour 0, RectGrowFullScreen, whole palette = that
colour, load the image into buf1/buf2, Copy2Svga, groups, MorphPal(0,255,4,MenuPal).
Leaving: SoundPlayQuiet(36), FadeToColor(normal colour 0).
Up/Down/Left/Right are PlayerResponse directions (keys/joystick/mouse); Fire
is PlayerResponse fire or Enter; Esc = KEY[1]. After a move input there is a
delay of 8 frames.

## Screen controls

- BootUp: Fire/Enter skips copyright (after 50 frames) and Viacom; skipping
  Viacom skips Hookstone too. Logo: Esc, Ctrl or Enter skip.
- AudioScreen (audio1.imx): cursor 1 = effects row, 6 = music row, 7 = exit
  (groups 1, 6, 7). Left/Right on the effects row: on (group 2) / off (3); on the
  music row: off (4, MusicEnd) / on (5, MusicPlay(28)). Fire on exit or Esc
  leaves; zoop.set is written either way. The row with the cursor pulses its
  current setting, the other row shows it lit.
- PlayModeScreen(mode) (levplay1.imx if mode == LEVELPLAY, else conplay1.imx):
  cursor 1 = level dial, 2 = difficulty. On the dial Left/Right turn it while
  held (Level 1-9, wraps); on difficulty Left/Right change Difficulty 1-5.
  Up/Down make no sound here. Fire/Enter anywhere returns 1, Esc returns 9
  (Fire wins). Sets Level = 1 on entry, LastLevel/LastDifficulty on leaving.
- KeyScreen (key1.imx): cursor 1-6 = up, down, left, right, fire, pause, 7 = exit.
  On rows 1-6 any key held other than an Up/Down input is assigned to the row
  (KeyRedefine: lowest scan code < 100 that is down; Ctrl+NumLock = Pause key 0xff;
  must have a sprite frame; must differ from the other five keys; P (0x19) only
  for pause). Fire/Enter on 7 returns 7, Esc 9. Options() then forces
  AuxInput = keyboard.
- OptionsScreen (options1.imx): cursor 1 audio, 2 keys, 3 joystick, 4 mouse, 5
  exit (groups cursor+1; position kept in OptionsCursor). Fire on 1/2/5 returns
  it, on 3/4 selects the control type (mouse only if MouseFound), Esc returns 9.

## Globals (proposed names; the file uses #defines onto the zoop.h placeholders)

| addr | proposed name | type | why |
|---|---|---|---|
| 13c3ac | TitleCursor | UWORD | BootUp sets 1; menu position of the title screen (0x21208, 0x2161a) |
| 13c3ae | OptionsCursor | UWORD | OptionsScreen start/leave position, BootUp sets 1 |
| 13c3b0 | DialSprite | UWORD[9] | sprite numbers of the level dial |
| 13c3c2 | DialPos | UWORD[9] | **zoop.h/data.txt say [8]**: 9 entries written (0x13c3c2+18 = 0x13c3d4) |
| 13c3d4 | DialSelect | WORD | dial sprite showing the selected level |
| 13c3d8 | MenuPal1 | UBYTE[768] | normal palette (*1.pal) |
| 13c6d8 | MenuPal2 | UBYTE[768] | lit palette (*2.pal) |
| 13c9d8 | MenuPal3 | UBYTE[768] | glow palette (*3.pal) |
| 13ccd8 | ScreenPal | UBYTE * (zoop.h: DWORD) | set to GPalette by every menu, never read |
| 13cdf4 | PalPhase | UBYTE | **zoop.h g_13cdf0[17][8] is wrong**: 0x13cdf0-3 unused, PalPhase byte at +4 |
| 13cdf8 | PalGroup | PALGROUP[16] | see above; struct defined in front.c |
| 13ce78 | MenuPal | UBYTE[768] | working palette |
| 13d178 / 17c / 180 | PalNormalP / PalGlowP / PalLitP | UBYTE * | always MenuPal1 / MenuPal3 / MenuPal2 |
| 13d184 | LogoX, LogoY, LogoTargetX, LogoTargetY, LogoDirX, LogoDirY, LogoSpeedX, LogoSpeedY | DWORD[4] each | g_13d184[8][4]; one entry per letter Z,O,O,P; 16.16 except the targets |
| 427ec | DialPoints | UWORD[360][2] | (x,y) round the level dial |
| 42d8c | PulseStep | UBYTE[40] (32 used) | pulse speed by phase/4 |
| 42db4/42de0/42df0/42e00 | LogoCellsZ/O1/O2/P | WORD[11/4/4/5][2] | block offsets of each letter in 32 px cells (zoop.h: UBYTE arrays, used through casts) |
| 42e14 | KeyScanCodes | UBYTE[54] | scan code of each key sprite frame |

## Uncertain

- AudioScreen calls WriteConfig() where the original has it inlined; the shared
  string literals suggest the source called it (inline function).
- PALGROUP.ColorEnd ((n+1)*16) is written only; name is a guess.
- LevelDialSetup stores `pos & ~1` into DialPos (and bl,0xfe); pos is always even.
- `steps = 20` in LevelDialNext/Prev is a variable in the original (k < steps/2
  is computed at run time).
- Return types of the screens: exit codes are WORD locals, returned as UWORD.
  front2 declares PlayModeScreen as `WORD PlaySetup(UWORD)`; the parameter is
  read as a signed WORD here (doesn't matter for 0/1).

## Names front2 uses for my functions (to reconcile)

LoadPalette = LoadPalette, PalGroupInit = MenuGlowInit, PalGroupLit = MenuGlowLight,
PalGroupCycle = MenuGlowUpdate, FillPalColor = FillPalette, FadeToColor = FadeToColour,
PlayModeScreen = PlaySetup, Options = OptionsMenu; front2's MENUGLOW/MenuGlow/MenuPulse
are my PALGROUP/PalGroup/PalPhase.

## PORT spots

- File paths: LoadPalette (gfx\\*.pal), PCXImageLoad of gfx\\zoopscr/copyrigh/viacom/
  hookston/audio1/levplay1/conplay1/key1/options1.imx, ReadConfig/WriteConfig zoop.set
  (fopen without NULL check in LoadPalette and WriteConfig).
- Keyboard state read directly: ZoopLogo (Esc/Ctrl/Enter), KeyRedefine (scans KEY[0..99],
  Ctrl+NumLock for Pause), all menus (KEY[K_ENTER], KEY[K_ESC]).
- Waits: every loop goes through WaitTimer (which has PORT_IDLE in zoop.c); the held
  Left/Right loops in PlayModeScreen poll PlayerResponse between dial steps that
  wait. No direct port I/O or video memory in this range.


front2: 0x21104-0x23a13
=======================

The second half of the front end: main menu, high scores, name entry, the big menu font, and the network lobby. No source survives, so all names are mine.
All 21 functions are decompiled. None is byte-identical under OW2. For each one I checked the sequence of calls, global references and compared constants against the original with a skeleton diff. The differences left come from OW2's code generation: loop rotation, block placement, merged stores and returns.

Functions
---------

| Addr | Name | Purpose | OW2 |
|---|---|---|---|
| 21104 | MainMenu | Main menu (player1.imx). Returns 1 continuous, 2 level, 3 network, 4 options, 9 quit | close: block order, constant folding of `PalGroup[sel+1]` |
| 21634 | TitleSequence | Called by Zoop() before each game. Runs the menu loop, sets GameMode, returns 9 to quit | close: block order |
| 2170c | FontCharIndex | Index of a char in FontChars (g_42e4c), or -1 | close: loop rotated |
| 21730 | LoadHiScores | Reads hisccon/hisclev.dat. If the file is missing, fills the default table | close: store order |
| 21958 | SaveHiScores | Writes the table | close: loop rotated |
| 219a0 | HiScoreInsert | Inserts GScore/Level/TotalKills/HiTime with an empty name. Returns place 0-4 or -1 | close: OW2 drops the `found` flag |
| 21b14 | FONTPrint | Big font text: one BIGFONT sprite per char, FONTUpdate imprints it, then sprites 0-155 are freed | close |
| 21d04 | FONTPrintNoSpace | Same, but spaces leave the background untouched | close |
| 21ee8 | GetKeyChar | First held letter, digit, '.' or space key. Returns the char and its scan code | close: OW2 merges the returns, drops `push edx` |
| 221e0 | EnterName | Name editor (see controls) | close |
| 225f0 | HiScoreEnterName | Asks the name for a new entry and fills it | close |
| 22710 | HiScoreSequence | High score screen. Returns 1 play again, 2 main menu | close |
| 22c50 | NetMessage | Centres a message on the 40-column line at y 33 | close |
| 22cbc | NetShowCountdown | Right-aligned 4-digit number at 560,33 (blank when 0) | close |
| 22d50 | NetEnterName | EnterName at 64,96, then 10 frames of NET_Update | close |
| 22dc4 | NetRankPlayers | Bubble sort of wins (self + nodes 0-2), with player numbers carried in NetRank | close |
| 22ec4 | NetShowSelf | Lobby line 0 (this machine) | close |
| 230ac | NetShowNextPlayer | Refreshes one lobby line per call (round robin over NetSlot) | close |
| 232d0 | NetShowNextSlot | Same for the "slots taken" screen (nodes 0-3) | close |
| 234e0 | NetSlotsTaken | "ZOOP SLOTS TAKEN" screen, shown when all 4 nodes are in use | close |
| 235cc | NetLobby | Network lobby (netplay1.imx). TRUE = start a network game | close |

Note: 0x23a13 starts the AIL DOS helper library (memcpy/lseek/read callers), so it is not part of this range.

Screens and controls
--------------------

`PlayerResponse` input (joystick, mouse or keys, depending on AuxInput) is used for all of these, and Enter always counts as fire.
Menu items are 16-colour palette bands that pulse when selected (PalGroup, owned by the first half).
Cursor moves repeat every 8 frames.

- **Main menu (player1.imx)**: up/down move between items 1, 2, 4 and 5.
  - Item 3 (network) is always skipped, so network play from the menu is disabled in the shipped game. You only reach the lobby through `NET_Logged_In`.
  - Fire selects the item. Esc jumps to Quit and fires.
  - Quit asks a question: left = yes (band 8), right = no (band 7), fire confirms, Esc = no. After "no" the cursor goes to item 1.
  - On exit the cursor is kept in g_13c3ac and the screen fades to palette colour 0.
- **High score screen (conscor1.imx, or levscor1.imx in level play)**: shows 5 rows at y 128+64n with these columns:
  - name at x 64
  - score, 7 digits, at x 176
  - kills, 5 digits, at x 328
  - time at x 440
  - level, 2 digits, at x 584

  If the game made the table, name entry runs on its row and the file is saved. Then up/down choose band 6 ("play again", returns 1) or band 7 (returns 2). Esc returns 2.
- **Name entry (EnterName)**:
  - Typing a letter, digit, '.' or space puts the char at the cursor and moves right (it stops at the last char). There is no auto-repeat: the screen keeps redrawing until the key is released.
  - Backspace moves back one and fills from there to the end with '&' (shown as '.').
  - Left/right move the cursor (20-frame repeat). Right stops at column 4, hardcoded.
  - Up/down step the char forward/back through FontChars `A-Z 0-9 ! + - . ? { } [ ] # : space` (12 frames), wrapping around. Starting from '&', up begins at space and down at '0'.
  - Enter or fire ends entry. The cursor char blinks with a period of 32 frames (16 frames on, 16 off), except while stepping.
- **Network lobby (netplay1.imx)**:
  - "SYNCHRONIZING PLAYERS" runs for 128 frames with fast look/pulse waits.
  - If all 4 nodes are taken, the "slots taken" screen shows instead and the lobby returns FALSE.
  - The first time in a session you enter a 5-char name at 64,96.
  - It shows up to 4 lines: name, score at column 9, wins at column 21, and a "rank" at column 31.
  - Up/down choose band 3 (start) or band 2 (leave).
  - Fire on start:
    - needs another node (`NETFindAnyPlayer`), otherwise it shows "WAIT FOR OTHER PLAYERS";
    - refuses while a game player is idle (`NETFindIdlePlayer`), showing "ZOOP GAME IN PROGRESS".
  - On start the player type becomes NET_GAME_PLAYER, NET_Player_Count becomes 1800, then 32 GRAPHICUpdates run.
  - Esc, or fire on leave, logs out: it clears the name, wins and score.
  - At 560,33 it shows `NETMaxPlayerCount()/60`, a seconds countdown.
- **Slots taken**: refreshes the 4 node lines until Enter, fire or Esc.

HISCCON.DAT / HISCLEV.DAT
-------------------------

There are two files: hisccon.dat for continuous play and hisclev.dat for level play (GameMode == LEVELPLAY), both in the current directory.
Each file is 140 bytes: 5 raw `HISCORE` records of 28 bytes, best first, little endian. The file has no header.

| Off | Size | Field |
|---|---|---|
| 0x00 | 8 | name: 5 chars + NUL. '&' = letter never set (drawn as '.'). Empty table: "....." |
| 0x08 | 4 | score (UDWORD, GScore). Compared unsigned |
| 0x0c | 4 | kills (TotalKills) |
| 0x10 | 2 | level (Level; shown zero-extended, so effectively UWORD) |
| 0x12 | 8 | time "H:MM:SS" (HiTime), NUL terminated |
| 0x1a | 2 | padding (whatever was in memory) |

The read has no validation. If the file is missing, the defaults are written in memory only; the file is created after the first entry.

Globals (proposed names; my file uses them as `#define` aliases of the zoop.h names)
--------------------------------------------------------------------------

| Addr | zoop.h | Proposed | Type | Why |
|---|---|---|---|---|
| 13c3ac | g_13c3ac | TitleCursor | WORD | main menu cursor (1-5) kept between visits |
| 13c3d8/6d8/9d8 | g_13c3d8.. | MenuPal1, MenuPal2, MenuPal3 | UBYTE[768] | xxx1/2/3.pal of the current screen |
| 13ce78 | g_13ce78 | MenuPal | UBYTE[768] | palette shown, built by the highlight code |
| 13ccd8 | g_13ccd8 | ScreenPal | UBYTE * | always set to GPalette here; zoop.h has DWORD, so I cast |
| 13ccdc | g_13ccdc | HiScores | HISCORE[5] | |
| 13cdf4 | g_13cdf0[0][4] | PalPhase | UBYTE | 0xff restarts the pulse after a cursor move |
| 13cdf8 | g_13cdf0[1..] | PalGroup | PALGROUP[16] (8 bytes: lit, first colour, ?, hold, DWORD glow) | g_13cdf0[17][8] in zoop.h is really a byte/pad + this array; laid over it with a macro |
| 13d210 | g_13d210 | NetWins | DWORD[4] | |
| 13d220 | g_13d220 | NetRank | DWORD[4] | |
| 13d230 | g_13d230 | NetLine | BYTE[35] | one lobby line (34 cols + NUL) |
| 13d254 | g_13d254 | NetSlot | DWORD | next lobby line to redraw |
| 42e4c | g_42e4c | FontChars | BYTE[48] | |

HISCORE fields (zoop.h): unk_08 → `score` (UDWORD), unk_0c → `kills` (DWORD), unk_10 → `level`. I propose **UWORD** for `level`: the original loads it zero-extended, so I cast `(UWORD)` once to match.
NET_Player_Wins: zoop.h has UWORD, but this code reads it with `sar` (signed). I cast `(WORD)` in NetRankPlayers and NetShowSelf; WORD may be the right type.

New defines: BIGFONT 42 (the sprite id, name guessed), K_BACKSPACE 0x0e, NET_NO_PLAYER 0, NET_SPECTATOR 1, NET_LOBBY 2 (the names for 1 and 2 are guesses).

Prototypes for other ranges (names are mine)
--------------------------------------------

Main module (ZOOP.OLD names, matched by function order and signature):

| Addr | Function |
|---|---|
| 10e38 | WaitTimer |
| 10f8c | SPal |
| 110fc | SetForFadeOut |
| 11130 | CopyPal |
| 113a4 | MorphPal |
| 11600 | Copy2Svga |
| 116d0 | MAPUpdateSetup |
| 11980 | SPRITEResetAll |
| 119dc | SPRITEGetFree |
| 11a90 | SPRITENewAnim |
| 12848 | NET_Update |
| 12870 | GRAPHICUpdate |
| 12e14 | FONTUpdate |
| 17f60 | PlayerResponse |
| 1a09c | RectGrowFullScreen |

First front-end half (descriptive names):

| Addr | Function | What it does |
|---|---|---|
| 1e5b0 | LoadPalette(name, pal) | reads 768 bytes |
| 1e5e4 | PalGroupInit() | |
| 1e6a4 | PalGroupLit(n) | copies band n from MenuPal3 into MenuPal |
| 1ea58 | PalGroupCycle() | one pulse step, then SetPal(MenuPal) |
| 1f7b8 | FillPalColor(pal, r, g, b) | |
| 1f7dc | FadeToColor(r, g, b) | |
| 2007c | PlayModeScreen(levelplay) | WORD, 1 = play |
| 20988 | ReadConfig() | |
| 210b8 | Options() | |

CRT: delay 2bb12 (i86.h), itoa 2aef0.

Bugs kept (`// BUG:` in the code) and odd behaviour
--------------------------------------------------

- SaveHiScores does not check whether fopen succeeded.
- In EnterName, the right-move limit is hardcoded as `pos < 4` and the blink uses `pos < 5`. All callers pass len 5, so this works.
- NetRankPlayers writes `NetWins[0] = -1` four times in a loop. This is harmless.
- NetLobby checks the cursor (`sel == 2`) rather than how the loop ended. Pressing Esc with the cursor on start therefore still announces this machine as a game player for 32 frames before it logs out.
- In MainMenu the quit question is band 8 = yes (left), band 7 = no (right). The yes/no bands are shown by copying band 0x40 into 0x70/0x80 and hidden again from band 0x90.

Uncertain
---------

- NetRank: player numbers 1-4 are sorted together with the wins. A tie fix-up then subtracts 1, 2, … from the entries tied with the leader. The lines show `NetRank[slot]` indexed by node, not by sorted position. The result looks meaningless, but I reproduced it exactly.
- HiScoreEnterName writes `name[6] = 0` past the NUL. It is kept as written.
- The original copies a high-score entry with inline `memcpy(...,28)` rather than a struct assignment, so I wrote memcpy.
- `NetLine[29 + i] = num[0]`: the original indexes with the loop counter left after the 2-digit loop, which is always 2, giving column 31. I kept it in that form.

PORT: spots
-----------

- File paths:
  - `gfx\player*.pal/.imx`, `gfx\conscor*`/`levscor1.imx`, `gfx\netplay*` (through LoadPalette and PCXImageLoad)
  - `hisccon.dat` / `hisclev.dat` (LoadHiScores, SaveHiScores, HiScoreSequence)
- Frame waits: every WaitTimer / GRAPHICUpdate loop (MainMenu, HiScoreSequence, HiScoreEnterName, NetEnterName, NetSlotsTaken, NetLobby).
- Busy-waits on the keyboard:
  - MainMenu `while (KEY[K_ESC])`
  - EnterName `while (KEY[lastkey])`, with `delay(4)`
  - the EnterName main loop uses `delay(4)` (CRT)
- GetKeyChar reads raw US scan codes from KEY[].
- `itoa` is not standard C; the port needs its own version.
- Video and palette work is all done through callees (Copy2Svga, SetPal, SPal, MorphPal); nothing here touches the hardware directly.
