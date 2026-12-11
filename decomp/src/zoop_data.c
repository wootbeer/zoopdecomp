/*
 * zoop_data.c - the main module's global data, in the order the original
 * declared it (the exe has them in this order; see data.txt for addresses).
 * Initialised tables are filled from GLOAD.EXE, not from ZOOP.OLD.
 * Also holds the front end module's initialised tables until that module
 * is written.
 */
#include "zoop.h"

//===========================================================================
// Main module, initialised (_DATA 0x423e8-0x427ec)
//===========================================================================

LEVEL LevelCon[MAXLEVELS] = {           // 0x423e8
/*   Spd  ColTh Kills WhichBombs  Bombs Bonus Image        Strb1 Strb2 */
    {  45, 35,  20, BMNONE     , 0, 10, "scr1.imx"  , 112, 112 },
    {  40, 35,  50, BMNONE     , 0, 12, "scr2.imx"  , 113, 113 },
    {  35, 35,  90, BM1        , 2, 12, "scr3.imx"  , 114, 114 },
    {  30, 35, 100, BM2        , 2, 14, "scr4.imx"  , 115, 115 },
    {  25, 35, 110, BM3        , 2, 14, "scr5.imx"  , 116, 116 },
    {  20, 35, 120, BM1+BM2    , 2, 16, "scr6.imx"  , 117, 117 },
    {  17, 35, 110, BM2+BM3    , 2, 16, "scr7.imx"  , 118, 118 },
    {  14, 35,  90, BM1+BM2+BM3, 2, 18, "scr8.imx"  , 119, 120 },
    {  11, 35,  80, BM1+BM2+BM3, 3, 18, "scr9.imx"  , 254, 254 },
    {   4, 35,  70, BM1+BM2+BM3, 3, 20, "scr10.imx" , 254, 254 }
};

UWORD DifficultyCon[5] = { 0, 30, 39, 47, 53 };   // 0x42528

LEVEL LevelLev[MAXLEVELS] = {           // 0x42534
    {  45, 35,  20, BMNONE     , 0, 10, "scr1.imx"  , 112, 112 },
    {  40, 35,  50, BMNONE     , 0, 12, "scr2.imx"  , 113, 113 },
    {  35, 35,  90, BM1        , 2, 12, "scr3.imx"  , 114, 114 },
    {  30, 35, 100, BM2        , 2, 14, "scr4.imx"  , 115, 115 },
    {  25, 35, 110, BM3        , 2, 14, "scr5.imx"  , 116, 116 },
    {  20, 35, 120, BM1+BM2    , 2, 16, "scr6.imx"  , 117, 117 },
    {  17, 35, 140, BM2+BM3    , 2, 16, "scr7.imx"  , 118, 118 },
    {  14, 35, 160, BM1+BM2+BM3, 2, 18, "scr8.imx"  , 119, 120 },
    {  11, 35, 180, BM1+BM2+BM3, 3, 18, "scr9.imx"  , 254, 254 },
    {  10, 35, 200, BM1+BM2+BM3, 3, 20, "scr10.imx" , 254, 254 }
};

UWORD DifficultyLev[5] = { 0, 14, 20, 25, 30 };   // 0x42674

LEVEL LevelNet[MAXLEVELS] = {           // 0x42680
    {  45, 35,  20, BMNONE     , 0, 50, "scr1.imx"  , 112, 112 },
    {  40, 35,  50, BMNONE     , 0, 52, "scr2.imx"  , 113, 113 },
    {  35, 35,  90, BM1        , 2, 52, "scr3.imx"  , 114, 114 },
    {  30, 35, 100, BM2        , 2, 54, "scr4.imx"  , 115, 115 },
    {  25, 35, 110, BM3        , 2, 54, "scr5.imx"  , 116, 116 },
    {  20, 35, 120, BM1+BM2    , 2, 56, "scr6.imx"  , 117, 117 },
    {  17, 35, 110, BM2+BM3    , 2, 56, "scr7.imx"  , 118, 118 },
    {  14, 35,  90, BM1+BM2+BM3, 2, 60, "scr8.imx"  , 119, 120 },
    {  11, 35,  80, BM1+BM2+BM3, 3, 60, "scr9.imx"  , 254, 254 },
    {   4, 35,  70, BM1+BM2+BM3, 3, 70, "scr10.imx" , 254, 254 }
};

UWORD DifficultyNet[5] = { 0, 30, 39, 47, 53 };   // 0x427c0

// 0x427cc: 6 byte local initialiser of 0x13244 (not a global)

// 0x427d4: probably "static" inside SetLevel (0x196a0), which does
// while(lev > 5) lev -= 6; MusicPlay(LevelMusic[lev]);
// Element type guess: 4 bytes, read as a word.
UDWORD LevelMusic[6] = { 29, 30, 31, 33, 32, 34 };


//===========================================================================
// Main module, uninitialised (BSS 0x4448c-0x13c375), declaration order
//===========================================================================

LEVEL *LevelSet;                         // 0x4448c
UWORD *DifficultySet;                    // 0x44490
struct meminfo MemInfo;                  // 0x44494
JOYSTICK Joy;                            // 0x444c4 struct is 30 bytes, 2 bytes alignment follow
UDWORD JoyNormalx;                       // 0x444e4
UDWORD JoyNormaly;                       // 0x444e8
PCXIMAGE BackPcx;                        // 0x444ec
PCXIMAGE GOverPcx;                       // 0x44874 no direct reference in the shipped code
SPRITE GSprite[NUMSPRITES];              // 0x44bfc
GFX GFXCas;                              // 0x48d9c
LINE GLine[NUMLINES];                    // 0x490a4
BOOL DangerLine[NUMLINES];               // 0x49144
WORD GLastQuad;                          // 0x49154
OBJECT *GOBJ;                            // 0x49158
UWORD *GFRM;                             // 0x4915c
UBYTE **GDAT;                            // 0x49160
ANIM **GANM;                             // 0x49164
UWORD Score[7];                          // 0x49168
UWORD Digit[7];                          // 0x49176
UWORD ODigit[7];                         // 0x49184
UWORD SKill[4];                          // 0x49192
UWORD KDigit[4];                         // 0x4919a
UWORD KODigit[4];                        // 0x491a2
UWORD SLevel[2];                         // 0x491aa
UWORD LDigit[2];                         // 0x491ae
UWORD LODigit[2];                        // 0x491b2
UDWORD AuxInput;                         // 0x491b8 CONTROL_*
BOOL MouseFound;                         // 0x491bc new (not in ZOOP.OLD); descriptive: main stores MOUSEReset() result here
UBYTE Key_Down;                          // 0x491bd scan code; default 0x2c (Z)
UBYTE Key_Up;                            // 0x491be default 0x1e (A)
UBYTE Key_Left;                          // 0x491bf default 0x33 (,)
UBYTE Key_Right;                         // 0x491c0 default 0x34 (.)
UBYTE Key_Fire;                          // 0x491c1 default 0x1d (Ctrl)
UBYTE Key_Pause;                         // 0x491c2 default 0x19 (P)
UWORD BonusRand;                         // 0x491c4
WORD BonusCount;                         // 0x491c6
WORD SpringFull;                         // 0x491c8
UWORD Spring[6];                         // 0x491ca
UWORD SpringMerge[6];                    // 0x491d6
BYTE HiTime[8];                          // 0x491e4 char arrays are 4-aligned by Watcom 10 (2 bytes alignment before)
UWORD GColorThreshold;                   // 0x491ec
DWORD TimeSpeed;                         // 0x491f0
BOOL SkipWait;                            // 0x491f4 new; byte flag used by 0x113dc, 0x12870, 0x1b0d8
DWORD FrameTime;                           // 0x491f8 new; used by 0x113dc, 0x12870, 0x1b0d8
WORD PlayerSpeed;                        // 0x491fc
WORD PlayerMoveBy;                       // 0x491fe
UWORD GPlayerMode;                       // 0x49200
UWORD GPlayerFacing;                     // 0x49202
WORD GPlayerRunLine;                     // 0x49204
UWORD GStartRunx;                        // 0x49206
UWORD GStartRuny;                        // 0x49208
UWORD LastLineKill;                      // 0x4920a
UDWORD GScore;                           // 0x4920c
UDWORD GBScore;                          // 0x49210
UDWORD Accum;                            // 0x49214
WORD WalkLine;                           // 0x49218
WORD LastKill;                           // 0x4921a
WORD NumBombs;                           // 0x4921c
WORD LastBombQuad;                       // 0x4921e
WORD LastBombKill;                       // 0x49220
BOOL BombTwoFired;                       // 0x49222
UWORD FireWait;                          // 0x49224
BOOL FireEnableStatus;                   // 0x49226
BOOL GGameOver;                          // 0x49227
BOOL DoingLeadIn;                        // 0x49228
UBYTE GPalette[768];                     // 0x4922c
UBYTE APalette[768];                     // 0x4952c
UBYTE WPalette[768];                     // 0x4982c
UBYTE TPalette[768];                     // 0x49b2c
DWORD LineState;                         // 0x49e2c BEING_BUILT/BUILT/WILL_KILL
WORD Level;                              // 0x49e30
WORD OldLevel;                           // 0x49e32
WORD Kills;                              // 0x49e34
WORD LevelBombs;                         // 0x49e36
WORD EnemyLeadIn;                        // 0x49e38
WORD GameMode;                           // 0x49e3a CONTINUE/LEVELPLAY/MULTI
UDWORD TotalKills;                       // 0x49e3c
UDWORD GBKills;                          // 0x49e40
UBYTE WhichBombs;                        // 0x49e44 BM1|BM2|BM3
BOOL DoBeam;                             // 0x49e45
BOOL Strobe;                             // 0x49e46
BYTE StrobeVal1;                         // 0x49e47
BYTE StrobeVal2;                         // 0x49e48
BYTE StrobeColor1;                       // 0x49e49
BYTE StrobeColor2;                       // 0x49e4a
BYTE StrobeR1;                           // 0x49e4b
BYTE StrobeR2;                           // 0x49e4c
BYTE StrobeG1;                           // 0x49e4d
BYTE StrobeG2;                           // 0x49e4e
BYTE StrobeB1;                           // 0x49e4f
BYTE StrobeB2;                           // 0x49e50
WORD StrobeSound;                        // 0x49e52
BOOL Bomb2Sound;                         // 0x49e54
UWORD DetailLevel;                       // 0x49e56
WORD NEWxpos;                            // 0x49e58
WORD NEWypos;                            // 0x49e5a
WORD NEWrquad;                           // 0x49e5c
WORD NEWquadline;                        // 0x49e5e
WORD NEWrcolor;                          // 0x49e60
WORD NEWspr;                             // 0x49e62
WORD MOVquadline;                        // 0x49e64
WORD MOVmx;                              // 0x49e66
WORD MOVmy;                              // 0x49e68
WORD MOVcx;                              // 0x49e6a
WORD MOVcy;                              // 0x49e6c
WORD MOVanm;                             // 0x49e6e
WORD AppearCount;                        // 0x49e70
WORD HoldBack;                           // 0x49e72
WORD HoldLine;                           // 0x49e74
TUPDATE MAPUpdate[MAPSIZE+MAPWIDTH];     // 0x49e78
UBYTE buf1[307200];                      // 0x59a58 graphic update buffer
UBYTE buf2[307200];                      // 0xa4a58 background buffer
UBYTE buf3[307200];                      // 0xefa58 transition buffer
UWORD bankstart[5];                      // 0x13aa58
UDWORD Yoffset[480];                     // 0x13aa64
UDWORD Moffset[MAPHEIGHT];               // 0x13b1e4
SVGA Svga;                               // 0x13b25c
BOOL NET_Installed;                      // 0x13b2bc
DWORD NET_Game;                          // 0x13b2c0
BYTE NET_Name_Letter[20];                // 0x13b2c4
DWORD NET_Name_Sprite[20];               // 0x13b2d8
DWORD NET_Name_Posx[20];                 // 0x13b328
BOOL NET_Logged_In;                      // 0x13b378
DWORD EVENT_AddBlock;                    // 0x13b37c
DWORD BlockAddAmount;                    // 0x13b380
DWORD BlockAddColor;                     // 0x13b384
DWORD EVENT_Bonus;                       // 0x13b388
DWORD EVENT_BlowUp;                      // 0x13b38c
DWORD EVENT_SpeedUp;                     // 0x13b390
DWORD SpeedUpDuration;                   // 0x13b394
DWORD OldSpeed;                          // 0x13b398
BOOL EVENT_AddTarget;                    // 0x13b39c
BOOL EVENT_Pause;                        // 0x13b39d
DWORD NETSEQUENCE;                       // 0x13b3a0
DWORD NETSEQUENCECOUNT;                  // 0x13b3a4
DWORD NETTARGETTYPE;                     // 0x13b3a8
UWORD Difficulty;                        // 0x13b3ac
UWORD LastDifficulty;                    // 0x13b3ae
WORD LastLevel;                          // 0x13b3b0
BYTE MemFree[12];                        // 0x13b3b4 char arrays are 4-aligned by Watcom 10 (2 bytes alignment before)
volatile UDWORD TimerCount;              // 0x13b3c0
HTIMER GameTimer;                        // 0x13b3c4
UDWORD CurrentTime;                      // 0x13b3c8 clock_t in ZOOP.OLD (Watcom: unsigned long)
UDWORD PauseTime;                        // 0x13b3cc clock_t in ZOOP.OLD (Watcom: unsigned long)
UDWORD GameTick;                         // 0x13b3d0
UDWORD GameClock;                        // 0x13b3d4
WORD PriSave[NUMSPRITES];               // 0x13b3d8 new; WORD per sprite, used only by 0x1522c; size from next global (guess)
DWORD MidSprite;                         // 0x13b568
DWORD JoyLastDir;                        // 0x13b56c no reference in the shipped code; placed by ZOOP.OLD order
DWORD JoyLastMov;                        // 0x13b570
UDWORD CircA[448*2];                     // 0x13b574 LoseSequence uses it as WORD tables
BOOL CheckUV;                            // 0x13c374

//===========================================================================
// Front end module, initialised (_DATA 0x427ec-0x42e7c); move these to the
// front end source when it is written. Layouts not worked out yet.
//===========================================================================

// 0x427ec (x, y) screen points, read by 0x1eb28/0x1ec34/0x1edf0
UWORD g_427ec[360][2] = {
    305, 168, 306, 168, 307, 168, 308, 168, 309, 168, 310, 168, 311, 168, 312, 168,
    313, 168, 314, 168, 315, 169, 316, 169, 317, 169, 318, 169, 319, 170, 320, 170,
    321, 170, 322, 170, 323, 171, 324, 171, 325, 171, 326, 172, 327, 172, 328, 173,
    329, 173, 330, 174, 331, 174, 332, 175, 333, 175, 334, 176, 334, 176, 335, 177,
    336, 177, 337, 178, 338, 178, 339, 179, 340, 180, 340, 180, 341, 181, 342, 182,
    343, 182, 344, 183, 344, 184, 345, 184, 346, 185, 347, 186, 347, 187, 348, 187,
    349, 188, 349, 189, 350, 190, 351, 191, 351, 191, 352, 192, 353, 193, 353, 194,
    354, 195, 354, 196, 355, 197, 355, 198, 356, 198, 356, 199, 357, 200, 357, 201,
    358, 202, 358, 203, 359, 204, 359, 205, 360, 206, 360, 207, 360, 208, 361, 209,
    361, 210, 361, 211, 361, 212, 362, 213, 362, 214, 362, 215, 362, 216, 363, 217,
    363, 218, 363, 219, 363, 220, 363, 221, 363, 222, 363, 223, 363, 224, 363, 225,
    363, 226, 363, 228, 363, 229, 363, 230, 363, 231, 363, 232, 363, 233, 363, 234,
    363, 235, 363, 236, 363, 237, 363, 238, 362, 239, 362, 240, 362, 241, 362, 242,
    361, 243, 361, 244, 361, 245, 361, 246, 360, 247, 360, 248, 360, 249, 359, 250,
    359, 251, 358, 252, 358, 253, 357, 254, 357, 255, 356, 256, 356, 257, 355, 258,
    355, 258, 354, 259, 354, 260, 353, 261, 353, 262, 352, 263, 351, 264, 351, 264,
    350, 265, 349, 266, 349, 267, 348, 268, 347, 268, 347, 269, 346, 270, 345, 271,
    344, 271, 344, 272, 343, 273, 342, 273, 341, 274, 340, 275, 340, 275, 339, 276,
    338, 277, 337, 277, 336, 278, 335, 278, 334, 279, 333, 279, 333, 280, 332, 280,
    331, 281, 330, 281, 329, 282, 328, 282, 327, 283, 326, 283, 325, 284, 324, 284,
    323, 284, 322, 285, 321, 285, 320, 285, 319, 285, 318, 286, 317, 286, 316, 286,
    315, 286, 314, 287, 313, 287, 312, 287, 311, 287, 310, 287, 309, 287, 308, 287,
    307, 287, 306, 287, 305, 287, 303, 288, 302, 287, 301, 287, 300, 287, 299, 287,
    298, 287, 297, 287, 296, 287, 295, 287, 294, 287, 293, 287, 292, 286, 291, 286,
    290, 286, 289, 286, 288, 285, 287, 285, 286, 285, 285, 285, 284, 284, 283, 284,
    282, 284, 281, 283, 280, 283, 279, 282, 278, 282, 277, 281, 276, 281, 275, 280,
    274, 280, 273, 279, 273, 279, 272, 278, 271, 278, 270, 277, 269, 277, 268, 276,
    267, 275, 267, 275, 266, 274, 265, 273, 264, 273, 263, 272, 263, 271, 262, 271,
    261, 270, 260, 269, 260, 268, 259, 268, 258, 267, 258, 266, 257, 265, 256, 264,
    256, 264, 255, 263, 254, 262, 254, 261, 253, 260, 253, 259, 252, 258, 252, 258,
    251, 257, 251, 256, 250, 255, 250, 254, 249, 253, 249, 252, 248, 251, 248, 250,
    247, 249, 247, 248, 247, 247, 246, 246, 246, 245, 246, 244, 246, 243, 245, 242,
    245, 241, 245, 240, 245, 239, 244, 238, 244, 237, 244, 236, 244, 235, 244, 234,
    244, 233, 244, 232, 244, 231, 244, 230, 244, 229, 243, 228, 244, 226, 244, 225,
    244, 224, 244, 223, 244, 222, 244, 221, 244, 220, 244, 219, 244, 218, 244, 217,
    245, 216, 245, 215, 245, 214, 245, 213, 246, 212, 246, 211, 246, 210, 246, 209,
    247, 208, 247, 207, 247, 206, 248, 205, 248, 204, 249, 203, 249, 202, 250, 201,
    250, 200, 251, 199, 251, 198, 252, 198, 252, 197, 253, 196, 253, 195, 254, 194,
    254, 193, 255, 192, 256, 191, 256, 191, 257, 190, 258, 189, 258, 188, 259, 187,
    260, 187, 260, 186, 261, 185, 262, 184, 263, 184, 263, 183, 264, 182, 265, 182,
    266, 181, 267, 180, 267, 180, 268, 179, 269, 178, 270, 178, 271, 177, 272, 177,
    273, 176, 273, 176, 274, 175, 275, 175, 276, 174, 277, 174, 278, 173, 279, 173,
    280, 172, 281, 172, 282, 171, 283, 171, 284, 171, 285, 170, 286, 170, 287, 170,
    288, 170, 289, 169, 290, 169, 291, 169, 292, 169, 293, 168, 294, 168, 295, 168,
    296, 168, 297, 168, 298, 168, 299, 168, 300, 168, 301, 168, 302, 168, 303, 167
};

UBYTE g_42d8c[40] = {           // 0x42d8c read by 0x1ea58
    0x01, 0x01, 0x01, 0x02, 0x02, 0x03, 0x03, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04,
    0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x03, 0x03, 0x02, 0x02, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01
};

UBYTE g_42db4[44] = {           // 0x42db4 address passed by 0x1f06c
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x00,
    0x02, 0x00, 0x02, 0x00, 0x01, 0x00, 0x03, 0x00, 0x02, 0x00, 0x03, 0x00
};

UBYTE g_42de0[16] = {           // 0x42de0 address passed by 0x1f06c
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00
};

UBYTE g_42df0[16] = {           // 0x42df0 address passed by 0x1f06c
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00
};

UBYTE g_42e00[20] = {           // 0x42e00 address passed by 0x1f06c
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x00, 0x00, 0x02, 0x00
};

UBYTE g_42e14[54] = {           // 0x42e14 scan codes for name entry (0x205e4)
    0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19,
    0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c, 0x0b, 0x02, 0x03, 0x04, 0x05, 0x06,
    0x07, 0x08, 0x09, 0x0a, 0x1d, 0x38, 0x1c, 0x0c, 0x0d, 0x2b, 0x53, 0x1a, 0x1b, 0x27, 0x28, 0x33,
    0x34, 0x35, 0x48, 0x50, 0x4b, 0x4d
};

// 0x42e4c name entry characters, no terminating NUL
BYTE g_42e4c[48] = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
    'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3', '4', '5',
    '6', '7', '8', '9', '!', '+', '-', '.', '?', '{', '}', '[', ']', '#', ':', ' '
};
