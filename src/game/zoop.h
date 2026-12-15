/*
 * zoop.h - shared declarations for the Zoop (1995) decompilation.
 *
 * Built for Watcom C/C++ 10.0 (byte match) and Open Watcom 2.0, and meant to
 * stay usable by GCC/Clang/MSVC for the port: C89, no declarations after
 * statements, // comments.
 *
 * Every struct offset and global address here comes from the disassembly of
 * GLOAD.EXE (code object at 0x10000, data object at 0x40000; the addresses
 * below are linear, i.e. data object offset + 0x40000).
 * "guess:" marks anything that is not backed by the code.
 *
 * Code layout of the game part of the exe (0x10000-0x23a13), by module:
 *   0x10000-0x10840  pcx.cpp / gfxcomp8.cpp (PCXIMAGE, GFX), Svga static ctor
 *   0x10840-0x10d08  sound.cpp
 *   0x10d08-0x1b988  main module (ZOOP.OLD is an older copy of it; main 0x1b524)
 *   0x1b988-0x1e5b0  gfxcomp8 asm blitters (256 run handlers, table 0x1cf6c)
 *   0x1e5b0-0x23a13  front end / hiscores / config / network lobby (new)
 * then the libraries: AIL DOS helpers 0x23a13, Watcom CRT, AIL 3.03,
 * network library, joystick/Svga/keyboard drivers, UniVBE.
 *
 * Structure packing: the original was NOT compiled with -zp1. LEVEL has a pad
 * byte after WhichBombs (stride 32), TUPDATE is 52 bytes, SPRITE is 84 with
 * holes at +3, +0x21, +0x3a, +0x52: natural alignment, i.e. -zp4 (or -zp8,
 * the same here since nothing is 8 bytes). Global BYTE arrays after a 2-byte
 * variable are 4-aligned (HiTime 0x491e4, MemFree 0x13b3b4).
 *
 * char is unsigned in Watcom (SPal(BYTE i,...) zero-extends i). BYTE is char
 * as in ZOOP.OLD; a port must compile with unsigned char
 * (GCC/Clang -funsigned-char, MSVC /J).
 */
#ifndef ZOOP_H
#define ZOOP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

//===========================================================================
// Base types (xtypes.h)
//===========================================================================

typedef char            BYTE;       // 8 bit, unsigned in Watcom (see above)
typedef unsigned char   UBYTE;      // 8 bit
typedef short           WORD;       // 16 bit signed (loaded with sar 16 / movsx)
typedef unsigned short  UWORD;      // 16 bit unsigned (loaded zero extended)
#if defined(__WATCOMC__)
typedef long            DWORD;      // 32 bit signed
typedef unsigned long   UDWORD;     // 32 bit unsigned
#else
typedef int             DWORD;      // 32 bit on every ABI the port targets
typedef unsigned int    UDWORD;
#endif
typedef unsigned char   BOOL;       // 1 byte; tested with xor eax,eax / mov al / cmp eax,1

#ifndef TRUE
#define TRUE    1
#endif
#ifndef FALSE
#define FALSE   0
#endif

//===========================================================================
// Definitions from ZOOP.OLD
// (checked) = the value is confirmed by the shipped code
//===========================================================================

#define MAXLEVELS       10          // (checked) LevelCon is 320 bytes = 10 * 32
#define MAPWIDTH        40          // (checked)
#define MAPHEIGHT       30          // (checked) Moffset[30]
#define MAPSIZE         MAPWIDTH*MAPHEIGHT  // (checked) loops to 0x4b0
#define NUMSPRITES      200         // (checked) GSprite is 16800 = 200 * 84
#define NUMLINES        16          // (checked) GLine 160 = 16 * 10

// Player I/O control (AuxInput)
#define CONTROL_JOYSTICK    0       // (checked) tfunc reads the joystick when AuxInput == 0
#define CONTROL_MOUSE       1
#define CONTROL_KEYBOARD    2

#define MOUSE_BUTTON_RIGHT  0xffff-1
#define MOUSE_BUTTON_LEFT   0xffff-2

// Player modes
#define INMIDDLE    0
#define RUNTO       1
#define RUNFROM     2

#define FACEUP      0
#define FACEDOWN    1
#define FACELEFT    2
#define FACERIGHT   3

#define FIRESTEP    32

// Animation defines
#define ADOWN       0
#define ARIGHT      1
#define AUP         2
#define ALEFT       3
#define AWDOWN      4
#define AWRIGHT     5
#define AWUP        6
#define AWLEFT      7

// Quadrant ids (SPRITE.quad, LINE.quad)
#define QUADTOP     1
#define QUADBOT     2
#define QUADLEFT    3
#define QUADRIGHT   4

// Game type (GameMode)
#define CONTINUE    0
#define LEVELPLAY   1
#define MULTI       2               // (checked) NET_Update compares GameMode with 2

// Holdback time for full line
#define HOLDBACKTIME    (24*16)

// Network
#define NET_Back_Color  237         // not seen as a constant in the shipped code

// Level bomb flags (LEVEL.WhichBombs, WhichBombs)
#define BMNONE      0               // (checked) values in the LevelCon table
#define BM1         1
#define BM2         2
#define BM3         4

#define DPMI_INT    0x31            // (checked) MemAvail

// LineState
#define BEING_BUILT 0
#define BUILT       1
#define WILL_KILL   2

// Player directions (joystick/mouse/keyboard readers)
#define PLAYERUP    1               // (checked) mouse reader 0x17e38: dy < -2 -> 1
#define PLAYERDOWN  2
#define PLAYERLEFT  3               // (checked) dx < -2 -> 3
#define PLAYERRIGHT 4               // (checked) dx > 2 -> 4

// SPRITE.dline when the sprite is not moving along a line (zoopspr.h)
#define NOLINE      0               // (checked) SPRITEResetAll clears dline to 0

// Joystick button bits in JOYSTICK.JOYd1 (drivers.hpp)
#define JOYafire    0x10            // (checked) button A
#define JOYbfire    0x20            // guess: name; button B bit

// Keyboard scan codes used with KEY[] (keydefs.hpp; names guess, values checked)
#define K_ESC       0x01
#define K_PAUSE     0x19            // P
#define K_ENTER     0x1c
#define K_FIRE      0x1d            // Ctrl
#define K_UP        0x48
#define K_LEFT      0x4b
#define K_RIGHT     0x4d
#define K_DOWN      0x50

// Network library player types (zoopnet.hpp)
#define NET_GAME_PLAYER 4           // (checked) 0x13244: NETGetPlayerType(p) == 4

//===========================================================================
// Structures
//===========================================================================

typedef struct TUPDATE      TUPDATE;
typedef struct SPRITE       SPRITE;
typedef struct LEVEL        LEVEL;
typedef struct LINE         LINE;
typedef struct ANIM         ANIM;
typedef struct OBJECT       OBJECT;
typedef struct GFX          GFX;
typedef struct PCXHEADER    PCXHEADER;
typedef struct PCXIMAGE     PCXIMAGE;
typedef struct JOYSTICK     JOYSTICK;
typedef struct SVGA         SVGA;
typedef struct SOUNDENTRY   SOUNDENTRY;
typedef struct HISCORE      HISCORE;
typedef struct ZOOPCONFIG   ZOOPCONFIG;

// Screen tile update record, one per 16x16 map cell (MAPUpdateSetup 0x116d0)
struct TUPDATE                      // size 0x34 (52)
{
    UWORD   x, y;                   // +0x00 +0x02
    UDWORD  offset;                 // +0x04 offset in the 640x480 screen
    UDWORD  bank1, bank2;           // +0x08 +0x0c VESA banks of the top/bottom part
    UBYTE   *start1, *start2;       // +0x10 +0x14 address in the 0xa0000 window
    UWORD   phase;                  // +0x18 (+0x1a pad)
    UBYTE   *buftop1, *bufbot1;     // +0x1c +0x20
    UBYTE   *buftop2, *bufbot2;     // +0x24 +0x28
    UWORD   lines1, lines2;         // +0x2c +0x2e
    BOOL    update1, update2;       // +0x30 +0x31 (+0x32 pad)
};

// Sprite (zoopspr.h; fields from ZOOP.OLD use, offsets from 0x11980-0x11d08)
struct SPRITE                       // size 0x54 (84)
{
    BOOL    active;                 // +0x00
    BOOL    update;                 // +0x01
    BOOL    forcedupdate;           // +0x02 (+0x03 pad)
    UWORD   pri;                    // +0x04 draw priority
    UWORD   id;                     // +0x06 sprite id (zoopspr.h)
    UWORD   quad;                   // +0x08 QUAD*
    UWORD   line;                   // +0x0a line number, 0 = none (the code zero-extends it)
    WORD    x, y;                   // +0x0c +0x0e
    WORD    oldx, oldy;             // +0x10 +0x12
    WORD    clag;                   // +0x14
    WORD    anim;                   // +0x16
    WORD    animpos;                // +0x18 (SPRITEPrepare sign-extends it)
    UWORD   animtime;               // +0x1a
    UWORD   animcnt;                // +0x1c
    BOOL    animtog;                // +0x1e
    BOOL    walk;                   // +0x1f
    BOOL    fly;                    // +0x20 (+0x21..0x23 pad)
    UBYTE   *image;                 // +0x24 compressed 32x32 image (BlitComp8Sprite32x32)
    WORD    xmov, ymov;             // +0x28 +0x2a
    WORD    xcnt, ycnt;             // +0x2c +0x2e
    WORD    dline;                  // +0x30 NOLINE when not moving on a line
    WORD    sline;                  // +0x32
    WORD    pline;                  // +0x34
    WORD    lx, ly;                 // +0x36 +0x38 (+0x3a pad)
    DWORD   xinc, yinc;             // +0x3c +0x40
    DWORD   lpx, lpy;               // +0x44 +0x48
    WORD    spawnid;                // +0x4c -1 = none
    UWORD   spawntime;              // +0x4e
    UWORD   spawncnt;               // +0x50 (+0x52 pad)
};

// Level definition (SetLevel 0x196a0)
struct LEVEL                        // size 0x20 (32)
{
    DWORD   Speed;                  // +0x00
    WORD    ColorThreshold;         // +0x04
    WORD    Kills;                  // +0x06
    UBYTE   WhichBombs;             // +0x08 BM* flags, read as a byte (+0x09 pad)
    WORD    Bombs;                  // +0x0a
    UWORD   BonusRand;              // +0x0c
    BYTE    BackImage[12];          // +0x0e "scrN.imx"
    UWORD   StrobeColor1;           // +0x1a
    UWORD   StrobeColor2;           // +0x1c (+0x1e pad)
};

// Line state (0x12e38 clears +0, +2, +6)
struct LINE                         // size 0x0a (10)
{
    UWORD   backcolor;              // +0x00 color of last sprite in line
    UWORD   count;                  // +0x02 count of sprites on line
    UWORD   killcount;              // +0x04 count of killer sprites on line
    UWORD   wait;                   // +0x06 wait value for line
    UWORD   quad;                   // +0x08 line quad
};

// DPMI 0x500 free memory information (MemAvail 0x10d08)
struct meminfo                      // size 0x30 (48)
{
    DWORD   LargestBlockAvail;      // +0x00
    DWORD   MaxUnlockedPage;        // +0x04
    DWORD   LargestLockablePage;    // +0x08
    DWORD   LinAddrSpace;           // +0x0c
    DWORD   NumFreePagesAvail;      // +0x10
    DWORD   NumPhysicalPagesFree;   // +0x14
    DWORD   TotalPhysicalPages;     // +0x18
    DWORD   FreeLinAddrSpace;       // +0x1c
    DWORD   SizeOfPageFile;         // +0x20
    DWORD   Reserved[3];            // +0x24
};

// Animation entry of a graphics object (GFX::Load 0x104a0)
struct ANIM                         // size 6
{
    UWORD   p1;                     // +0x00 guess: names (first frame?)
    UWORD   p2;                     // +0x02
    UWORD   p3;                     // +0x04
};

// Graphics object as loaded from the 'GFXD'/'FRAM'/'USER' chunks (GFX::Load 0x104a0)
struct OBJECT                       // size 0x18 (24)
{
    UWORD   unk_00;                 // +0x00 guess: width
    UWORD   unk_02;                 // +0x02 guess: height
    UWORD   *FRMList;               // +0x04 frame list (GFRM = GOBJ->FRMList)
    UBYTE   **GData;                // +0x08 frame image pointers (GDAT)
    UWORD   numanims;               // +0x0c descriptive (+0x0e pad)
    UWORD   *ASpeed;                // +0x10 animation speeds
    ANIM    **AData;                // +0x14 animations (GANM)
};

// Graphics file (gfx\zoop.out)
struct GFX                          // size 0x308 (776)
{
    FILE    *fp;                    // +0x000 open while loading
    OBJECT  *OBJList;               // +0x004 (GOBJ = GFXCas.OBJList)
    UBYTE   palette[768];           // +0x008
};

// ZSoft PCX header (the .imx files are PCX xor 0xaa)
struct PCXHEADER                    // size 0x80 (128)
{
    UBYTE   manufacturer;           // +0x00
    UBYTE   version;                // +0x01
    UBYTE   encoding;               // +0x02
    UBYTE   bitsperpixel;           // +0x03
    WORD    xmin, ymin;             // +0x04 +0x06
    WORD    xmax, ymax;             // +0x08 +0x0a
    WORD    hdpi, vdpi;             // +0x0c +0x0e
    UBYTE   colormap[48];           // +0x10
    UBYTE   reserved;               // +0x40
    UBYTE   nplanes;                // +0x41
    WORD    bytesperline;           // +0x42
    WORD    paletteinfo;            // +0x44
    WORD    hscreen;                // +0x46
    WORD    vscreen;                // +0x48
    UBYTE   filler[54];             // +0x4a
};

// PCX image (PCXIMAGE::Load 0x10034)
struct PCXIMAGE                     // size 0x388 (904)
{
    PCXHEADER header;               // +0x000
    UWORD   width;                  // +0x080 xmax-xmin+1
    UWORD   height;                 // +0x082 ymax-ymin+1
    UWORD   linebytes;              // +0x084
    UWORD   bits;                   // +0x086 must be 8
    UBYTE   palette[768];           // +0x088
};

// Joystick state (drivers library, JOYRead 0x2ad34)
struct JOYSTICK                     // size 0x1e (30); Joy is followed by 2 bytes of alignment
{
    UWORD   JOY1x, JOY1y;           // +0x00 +0x02 guess: names; raw axis counts
    UWORD   JOY2x, JOY2y;           // +0x04 +0x06
    UWORD   unk_08;                 // +0x08 raw port 0x201 bits
    UWORD   unk_0a[4];              // +0x0a axis thresholds, stick 1
    UWORD   unk_12[4];              // +0x12 axis thresholds, stick 2
    UWORD   JOYd1;                  // +0x1a stick 1 direction/button bits (JOYafire)
    UWORD   JOYd2;                  // +0x1c stick 2
};

// Svga driver object (svga.hpp; methods at 0x2b0f0-0x2b7d8)
struct SVGA                         // size 0x60 (96), from the next global
{
    UWORD   chipset;                // +0x00 guess: name; 9 = VESA, 0xb/0xc/0xd need cleanup in Exit
    UBYTE   unk_02[0x58];           // +0x02
    UBYTE   bank;                   // +0x5a current bank, 0xff = none (SetBank)
    UBYTE   oldmode;                // +0x5b BIOS mode to restore (GraphOff)
    UBYTE   unk_5c;                 // +0x5c cleared by GraphOn
    BOOL    VesaFirst;              // +0x5d (static ctor 0x10010 sets FALSE)
    UBYTE   unk_5e[2];              // +0x5e
};

// AIL handles
typedef struct AIL_MDI_DRIVER *HMDIDRIVER;
typedef struct AIL_DIG_DRIVER *HDIGDRIVER;
typedef struct AIL_SEQUENCE   *HSEQUENCE;
typedef struct AIL_WAVE_SYNTH *HWAVE;
typedef DWORD                 HTIMER;

// Sound table entry (sound.cpp, SoundLoad 0x10968)
struct SOUNDENTRY                   // size 0x0c (12)
{
    HSEQUENCE seq;                  // +0x00 HSEQUENCE playing it, set by SoundPlay
    void    *data;                  // +0x04 file image (FILE_read)
    DWORD   seqnum;                 // +0x08 XMIDI sequence number
};

// High score entry (front end, defaults set by 0x21730)
struct HISCORE                      // size 0x1c (28)
{
    BYTE    name[8];                // +0x00 "....."
    UDWORD  score;                  // +0x08
    DWORD   kills;                  // +0x0c TotalKills
    UWORD   level;                  // +0x10 Level (zero extended when shown)
    BYTE    time[8];                // +0x12 "0:00:00" (+0x1a pad)
};

// Menu palette group: colours n*16..n*16+15 of the menu screens (0x1e5e4-0x1ea58)
typedef struct PALGROUP PALGROUP;
struct PALGROUP                     // size 8
{
    BOOL    Pulse;                  // +0 selected: pulses between the lit and glow palettes
    UBYTE   ColorEnd;               // +1 (n+1)*16, written only
    UBYTE   pad;                    // +2
    BOOL    Lit;                    // +3 shown with the lit palette
    DWORD   Flash;                  // +4 fades from lit back to normal, 0x7f..0 step 4
};

// zoop.set file image (ReadConfig 0x20988, written by 0x20a6c)
struct ZOOPCONFIG                   // size 0x0c (12)
{
    UDWORD  AuxInput;               // +0x00 CONTROL_*
    UBYTE   Key_Down;               // +0x04 scan codes
    UBYTE   Key_Up;                 // +0x05
    UBYTE   Key_Left;               // +0x06
    UBYTE   Key_Right;              // +0x07
    UBYTE   Key_Fire;               // +0x08
    UBYTE   Key_Pause;              // +0x09
    BOOL    SoundFx;                // +0x0a
    BOOL    SoundMusic;             // +0x0b
};

// Size checks, 32-bit builds only (pointers are 4 bytes in the original)
#if defined(__WATCOMC__) || defined(__i386__) || defined(_M_IX86)
#define ZOOP_CHECK_SIZE(t, n) typedef char zoop_size_##t[(sizeof(t) == (n)) ? 1 : -1]
ZOOP_CHECK_SIZE(TUPDATE, 52);
ZOOP_CHECK_SIZE(SPRITE, 84);
ZOOP_CHECK_SIZE(LEVEL, 32);
ZOOP_CHECK_SIZE(LINE, 10);
ZOOP_CHECK_SIZE(ANIM, 6);
ZOOP_CHECK_SIZE(OBJECT, 24);
ZOOP_CHECK_SIZE(GFX, 776);
ZOOP_CHECK_SIZE(PCXHEADER, 128);
ZOOP_CHECK_SIZE(PCXIMAGE, 904);
ZOOP_CHECK_SIZE(JOYSTICK, 30);
ZOOP_CHECK_SIZE(SVGA, 96);
ZOOP_CHECK_SIZE(SOUNDENTRY, 12);
ZOOP_CHECK_SIZE(HISCORE, 28);
ZOOP_CHECK_SIZE(ZOOPCONFIG, 12);
typedef char zoop_size_meminfo[(sizeof(struct meminfo) == 48) ? 1 : -1];
#endif

//===========================================================================
// Miles AIL 3.03 (only what the game uses; not the real header)
// All AIL entry points are cdecl. Watcom 10.0's cdecl lets the callee
// modify EBX, so callers save it; the pragma gives OW2 the same behaviour.
//===========================================================================


#define SEQ_DONE        2           // AIL_sequence_status

#if defined(__WATCOMC__)
#pragma aux AILCC "_*" parm caller [] value [eax] modify [eax ebx ecx edx]
#define AILCALL                     // via #pragma aux (AILCC) below
#define CDECL   __cdecl
#elif defined(_MSC_VER)
#define AILCALL __cdecl
#define CDECL   __cdecl
#else
#define AILCALL                     // cdecl is the default
#define CDECL
#endif

#ifdef __cplusplus
extern "C" {
#endif
void        AILCALL AIL_startup(void);                                       // 24d73
void        AILCALL AIL_shutdown(void);                                      // 24eef
DWORD       AILCALL AIL_set_preference(UDWORD number, DWORD value);          // 24f82
HTIMER      AILCALL AIL_register_timer(void *callback);                    // 257dc callback is cdecl (tfunc)
void        AILCALL AIL_set_timer_frequency(HTIMER timer, UDWORD hertz);     // 25a30
void        AILCALL AIL_start_timer(HTIMER timer);                           // 25bfa
void        AILCALL AIL_release_timer_handle(HTIMER timer);                  // 25d98
DWORD       AILCALL AIL_install_DIG_INI(HDIGDRIVER *dig);                    // 260ac
DWORD       AILCALL AIL_install_MDI_INI(HMDIDRIVER *mdi);                    // 27be8
HSEQUENCE   AILCALL AIL_allocate_sequence_handle(HMDIDRIVER mdi);            // 27e27
DWORD       AILCALL AIL_init_sequence(HSEQUENCE s, void *start, DWORD num);  // 27f79
void        AILCALL AIL_start_sequence(HSEQUENCE s);                         // 28072
void        AILCALL AIL_stop_sequence(HSEQUENCE s);                          // 280df
void        AILCALL AIL_resume_sequence(HSEQUENCE s);                        // 2814c
void        AILCALL AIL_end_sequence(HSEQUENCE s);                           // 281b9
void        AILCALL AIL_set_sequence_volume(HSEQUENCE s, DWORD vol, DWORD ms); // 282a8
UDWORD      AILCALL AIL_sequence_status(HSEQUENCE s);                        // 283a0
void        AILCALL AIL_set_digital_master_volume(HDIGDRIVER dig, DWORD vol); // 26fc4
void        AILCALL AIL_set_XMIDI_master_volume(HMDIDRIVER mdi, DWORD vol);  // 28734
HWAVE       AILCALL AIL_create_wave_synthesizer(HDIGDRIVER dig, HMDIDRIVER mdi,
                                                void *wave_lib, DWORD polyphony); // 29d79
// AIL DOS support library (names guess: from memory of the AIL 3 DOS API)
void *      AILCALL FILE_read(char *name, void *dest);                       // 2423a dest NULL = allocate
DWORD       AILCALL FILE_size(char *name);                                   // 241ee
DWORD       AILCALL AIL_vmm_lock(void *p, UDWORD size);                      // 23c03
#ifdef __cplusplus
}
#endif

#if defined(__WATCOMC__)
#pragma aux (AILCC) AIL_startup
#pragma aux (AILCC) AIL_shutdown
#pragma aux (AILCC) AIL_set_preference
#pragma aux (AILCC) AIL_register_timer
#pragma aux (AILCC) AIL_set_timer_frequency
#pragma aux (AILCC) AIL_start_timer
#pragma aux (AILCC) AIL_release_timer_handle
#pragma aux (AILCC) AIL_install_DIG_INI
#pragma aux (AILCC) AIL_install_MDI_INI
#pragma aux (AILCC) AIL_allocate_sequence_handle
#pragma aux (AILCC) AIL_init_sequence
#pragma aux (AILCC) AIL_start_sequence
#pragma aux (AILCC) AIL_stop_sequence
#pragma aux (AILCC) AIL_resume_sequence
#pragma aux (AILCC) AIL_end_sequence
#pragma aux (AILCC) AIL_set_sequence_volume
#pragma aux (AILCC) AIL_sequence_status
#pragma aux (AILCC) AIL_set_digital_master_volume
#pragma aux (AILCC) AIL_set_XMIDI_master_volume
#pragma aux (AILCC) AIL_create_wave_synthesizer
#pragma aux (AILCC) FILE_read
#pragma aux (AILCC) FILE_size
#pragma aux (AILCC) AIL_vmm_lock
#endif

//===========================================================================
// Other libraries (Watcom register calling unless noted)
//===========================================================================

// Svga driver (svga.hpp, C++ class SVGA)
BOOL  SvgaInit(SVGA *s);                        // 2b0f0 FALSE = no supported card
void  SvgaExit(SVGA *s);                        // 2b5dc
void  SvgaGraphOn640x480x256(SVGA *s);          // 2b650
void  SvgaSetBank(SVGA *s, UBYTE bank);         // 2b6d8
void  SvgaCls(SVGA *s);                         // 2b6ec clears all 5 banks
void  SvgaGraphOff640x480x256(SVGA *s);         // 2b784

// UniVBE (uvbelib.h), cdecl
#ifdef __cplusplus
extern "C" {
#endif
int   CDECL UV_install(char *driverpath, int flag); // 2bfc8 returns 1 (TRUE) on success
void  CDECL UV_exit(void);                          // 2bf4c
#ifdef __cplusplus
}
#endif

// Joystick (drivers.hpp)
void  JOYTime(void);                            // 2ac9b calibrates the read loop count
void  JOYRead(JOYSTICK *j);                     // 2ad34 JOYRead(Joy) in ZOOP.OLD (reference)

// Keyboard (drivers.hpp): int 9 handler filling KEY[]
void  KEYSetup(void);                           // 2ba44
void  KEYReset(void);                           // 2ba8c

// Network library (zoopnet.hpp). p = node index 0..3.
// NETInit/NETFinish are not linked: the shipped main sets NET_Installed itself.
void  NETSetLookWait(DWORD n);                  // 2a248 ZOOP.OLD: NETSetLookWait(16)
void  NETSetPulseWait(DWORD n);                 // 2a258 ZOOP.OLD: NETSetPulseWait(32)
void  NETUserCycle(void);                       // 2a274 send/receive, called by NET_Update
void  NETPlayerInit(void);                      // 2a648 guess: not called by the game
void  NETClearNames(void);                      // 2a680 descriptive
DWORD NETFindGamePlayer(void);                  // 2a6c8
DWORD NETFindAnyPlayer(void);                   // 2a6f4 descriptive
DWORD NETCheckEvent(void);                      // 2a72c sets NET_Player_Event/Value
void  NETSendEvent(DWORD p, BYTE ev, DWORD val);  // 2a74c
DWORD NETRandomPlayer(void);                    // 2a7c0 -1 = none
void  NETSendAllPlayers(BYTE ev, DWORD val);    // 2a828
void  NETSetPlayerLevelSprings(void);           // 2a870
DWORD NETIsPlayer(DWORD p);                     // 2a940 descriptive
char *NETGetPlayerName(DWORD p);                // 2a978 NULL = none
DWORD NETGetPlayerType(DWORD p);                // 2a9bc NET_GAME_PLAYER
DWORD NETGetPlayerWins(DWORD p);                // 2a9d0 descriptive
DWORD NETGetPlayerScore(DWORD p);               // 2aa18 descriptive
DWORD NETFindPlayerFrom(void);                  // 2aa5c sender of the last event
DWORD NETNotFull(void);                         // 2aa9c descriptive
DWORD NETFindIdlePlayer(void);                  // 2aaec descriptive: game player with count 0
DWORD NETMaxPlayerCount(void);                  // 2ab10 descriptive

// gfxcomp8 asm blitters (extern "C" in ZOOP.OLD, i.e. Watcom register calling)
void  BlitComp8Sprite32x32(UBYTE *image, UBYTE *dest);  // 1d36c
void  BlitComp8SSprite32x32(UBYTE *image, UBYTE *dest); // 1d948 clears the destination first

// Inline asm from ZOOP.OLD (main module); bytes match 0x123a5 and SPal 0x10f8c
#if defined(__WATCOMC__)
extern void BUFBlitTile32x32(UBYTE *, UBYTE *, DWORD);
#pragma aux BUFBlitTile32x32 = \
    "mov ecx,ebx" \
    "mov esi,eax" \
    "mov edi,edx" \
    "jmp dotileblit" \
    "dotileblit:" \
    "mov eax,[esi]" \
    "mov [edi],eax" \
    "mov eax,[esi+4]" \
    "mov [edi+4],eax" \
    "mov eax,[esi+8]" \
    "mov [edi+8],eax" \
    "mov eax,[esi+12]" \
    "mov [edi+12],eax" \
    "add esi,640" \
    "add edi,640" \
    "dec ecx" \
    "jnz dotileblit" \
    parm caller [eax] [edx] [ebx] modify [eax esi edi ecx];

extern void PalDac(DWORD, DWORD);
#pragma aux PalDac = \
    "mov ebx,edx" \
    "mov dx,03c8h" \
    "out dx,al" \
    "inc dx" \
    "mov eax,ebx" \
    "out dx,al" \
    "shr eax,8" \
    "out dx,al" \
    "shr eax,8" \
    "out dx,al" \
    parm caller [eax] [edx] modify [eax ebx edx];
#else
void BUFBlitTile32x32(UBYTE *src, UBYTE *dst, DWORD lines);  // 16 bytes x lines, pitch 640
void PalDac(DWORD index, DWORD bgr);                          // VGA DAC write, 0x00BBGGRR
#endif

//===========================================================================
// Game functions called across modules (names certain)
//===========================================================================

// pcx.cpp / gfx (C++ methods, this first)
BOOL  PCXImageLoad(PCXIMAGE *p, char *name, UBYTE *buf);   // 10034 PCXIMAGE::Load
BOOL  GFXLoad(GFX *g, char *name);                         // 104a0 GFX::Load
void  SvgaStaticInit(void);                                     // 10010
void  PCXImageDecode(PCXIMAGE *p, UBYTE *buf, UDWORD len);      // 1001c
void  PCXImageReadImage(PCXIMAGE *p, UBYTE *buf, FILE *fp);     // 1026c
void  PCXImageReadLine(PCXIMAGE *p, UBYTE *dest, FILE *fp);     // 1033c
void  GFXSkip(GFX *g, DWORD n);                                 // 103ac
BOOL  GFXFind(GFX *g, char *tag);                               // 103c4
void  GFXReadWord(GFX *g, UWORD *w);                            // 10450
void  GFXReadDword(GFX *g, DWORD *d);                           // 1046c
void  GFXRead(GFX *g, void *buf, DWORD size);                   // 10488

// sound.cpp
void  SoundInit(void);                          // 10840
void  SoundLoad(char *name, DWORD seqnum);      // 10968
void  SoundPlay(UWORD n);                       // 109cc volume 120
void  SoundPlayQuiet(UWORD n);                  // 10a8c descriptive: same at volume 38
void  MusicPlay(UWORD n);                       // 10be8
void  MusicEnd(void);                           // 10c7c
void  SoundFree(void);                          // 10cc4
void  SoundStop(UWORD n);                                       // 10b4c
void  SoundEnd(UWORD n);                                        // 10b80
void  SoundResume(UWORD n);                                     // 10bb4
void  MusicStop(void);                                          // 10c58
void  MusicResume(void);                                        // 10ca0
void  SoundVolume(DWORD music, DWORD digital);                  // 10cd0

// main module timer callback, "void cdecl tfunc(void)" in ZOOP.OLD. It uses
// EBX without saving it (10.0 cdecl), hence the AILCC pragma.
void  AILCALL tfunc(void);                      // 10db0
#if defined(__WATCOMC__)
#pragma aux (AILCC) tfunc
#endif

//===========================================================================
// Data globals (linear address; ordered by address)
//===========================================================================
// Layout rule (checked for all 152 main module BSS globals): declaration
// order, natural alignment, and char arrays aligned to 4. Open Watcom 2
// reorders BSS by size, so only Watcom 10 reproduces these addresses.

// ---- main module (ZOOP.OLD) ----
extern LEVEL LevelCon[MAXLEVELS];            // 0423e8 initialised, continuous play
extern UWORD DifficultyCon[5];               // 042528 initialised
extern LEVEL LevelLev[MAXLEVELS];            // 042534 initialised, level play
extern UWORD DifficultyLev[5];               // 042674 initialised
extern LEVEL LevelNet[MAXLEVELS];            // 042680 initialised, network play
extern UWORD DifficultyNet[5];               // 0427c0 initialised
extern UDWORD LevelMusic[6];                 // 0427d4 initialised {29,30,31,33,32,34}; descriptive: SetLevel 0x196a0 does while(lev>5) lev-=6; MusicPlay(LevelMusic[lev]) (ZOOP.OLD had a switch). Placed after the 0x13244 local initialiser, so probably a static local of SetLevel; type guess (read as low word of 4-byte entries)

// ---- front end / lobby module ----
extern UWORD DialPoints[360][2];                // 0427ec initialised (x,y) screen points, read by 0x1eb28/0x1ec34/0x1edf0
extern UBYTE PulseStep[40];                    // 042d8c initialised byte table, read by 0x1ea58
extern WORD LogoCellsZ[22];                    // 042db4 initialised, (dx,dy) cells of a logo letter
extern WORD LogoCellsO1[8];                    // 042de0 initialised, (dx,dy) cells of a logo letter
extern WORD LogoCellsO2[8];                    // 042df0 initialised, (dx,dy) cells of a logo letter
extern WORD LogoCellsP[10];                    // 042e00 initialised, (dx,dy) cells of the P of the logo
extern UBYTE KeyScanCodes[54];                    // 042e14 initialised scan codes A-Z,0-9,... for name entry (0x205e4)
extern BYTE FontChars[48];                     // 042e4c initialised "ABC...XYZ0123456789!+-.?{}[]#: " (no NUL), name entry characters (0x2170c, 0x221e0)

// ---- sound module ----
extern HMDIDRIVER SoundMdi;                  // 044138 descriptive; AIL_install_MDI_INI(&SoundMdi)
extern HDIGDRIVER SoundDig;                  // 04413c descriptive; AIL_install_DIG_INI(&SoundDig)
extern UWORD SoundCount;                     // 044140 descriptive; number of SoundLoad()ed files
extern SOUNDENTRY SoundTable[64];            // 044144 descriptive; filled by SoundLoad
extern HSEQUENCE SoundSeq[16];               // 044444 descriptive; [0]=music, [1..15]=effects
extern BOOL SoundInstalled;                  // 044488 descriptive; set by SoundInit, checked by every sound function
extern BOOL SoundFx;                         // 044489 ZOOP.OLD name (main: SoundFx=TRUE)
extern BOOL SoundMusic;                      // 04448a ZOOP.OLD name (main: SoundMusic=TRUE)

// ---- main module (ZOOP.OLD) ----
extern LEVEL *LevelSet;                      // 04448c
extern UWORD *DifficultySet;                 // 044490
extern struct meminfo MemInfo;               // 044494
extern JOYSTICK Joy;                         // 0444c4 struct is 30 bytes, 2 bytes alignment follow
extern UDWORD JoyNormalx;                    // 0444e4
extern UDWORD JoyNormaly;                    // 0444e8
extern PCXIMAGE BackPcx;                     // 0444ec
extern PCXIMAGE GOverPcx;                    // 044874 no direct reference in the shipped code
extern SPRITE GSprite[NUMSPRITES];           // 044bfc
extern GFX GFXCas;                           // 048d9c
extern LINE GLine[NUMLINES];                 // 0490a4
extern BOOL DangerLine[NUMLINES];            // 049144
extern WORD GLastQuad;                       // 049154
extern OBJECT *GOBJ;                         // 049158
extern UWORD *GFRM;                          // 04915c
extern UBYTE **GDAT;                         // 049160
extern ANIM **GANM;                          // 049164
extern UWORD Score[7];                       // 049168
extern UWORD Digit[7];                       // 049176
extern UWORD ODigit[7];                      // 049184
extern UWORD SKill[4];                       // 049192
extern UWORD KDigit[4];                      // 04919a
extern UWORD KODigit[4];                     // 0491a2
extern UWORD SLevel[2];                      // 0491aa
extern UWORD LDigit[2];                      // 0491ae
extern UWORD LODigit[2];                     // 0491b2
extern UDWORD AuxInput;                      // 0491b8 CONTROL_*
extern BOOL MouseFound;                      // 0491bc new (not in ZOOP.OLD); descriptive: main stores MOUSEReset() result here
extern UBYTE Key_Down;                       // 0491bd scan code; default 0x2c (Z)
extern UBYTE Key_Up;                         // 0491be default 0x1e (A)
extern UBYTE Key_Left;                       // 0491bf default 0x33 (,)
extern UBYTE Key_Right;                      // 0491c0 default 0x34 (.)
extern UBYTE Key_Fire;                       // 0491c1 default 0x1d (Ctrl)
extern UBYTE Key_Pause;                      // 0491c2 default 0x19 (P)
extern UWORD BonusRand;                      // 0491c4
extern WORD BonusCount;                      // 0491c6
extern WORD SpringFull;                      // 0491c8
extern UWORD Spring[6];                      // 0491ca
extern UWORD SpringMerge[6];                 // 0491d6
extern BYTE HiTime[8];                       // 0491e4 char arrays are 4-aligned by Watcom 10 (2 bytes alignment before)
extern UWORD GColorThreshold;                // 0491ec
extern DWORD TimeSpeed;                      // 0491f0
extern BOOL SkipWait;                         // 0491f4 new; byte flag used by 0x113dc, 0x12870, 0x1b0d8
extern DWORD FrameTime;                        // 0491f8 new; used by 0x113dc, 0x12870, 0x1b0d8
extern WORD PlayerSpeed;                     // 0491fc
extern WORD PlayerMoveBy;                    // 0491fe
extern UWORD GPlayerMode;                    // 049200
extern UWORD GPlayerFacing;                  // 049202
extern WORD GPlayerRunLine;                  // 049204
extern UWORD GStartRunx;                     // 049206
extern UWORD GStartRuny;                     // 049208
extern UWORD LastLineKill;                   // 04920a
extern UDWORD GScore;                        // 04920c
extern UDWORD GBScore;                       // 049210
extern UDWORD Accum;                         // 049214
extern WORD WalkLine;                        // 049218
extern WORD LastKill;                        // 04921a
extern WORD NumBombs;                        // 04921c
extern WORD LastBombQuad;                    // 04921e
extern WORD LastBombKill;                    // 049220
extern BOOL BombTwoFired;                    // 049222
extern UWORD FireWait;                       // 049224
extern BOOL FireEnableStatus;                // 049226
extern BOOL GGameOver;                       // 049227
extern BOOL DoingLeadIn;                     // 049228
extern UBYTE GPalette[768];                  // 04922c
extern UBYTE APalette[768];                  // 04952c
extern UBYTE WPalette[768];                  // 04982c
extern UBYTE TPalette[768];                  // 049b2c
extern DWORD LineState;                      // 049e2c BEING_BUILT/BUILT/WILL_KILL
extern WORD Level;                           // 049e30
extern WORD OldLevel;                        // 049e32
extern WORD Kills;                           // 049e34
extern WORD LevelBombs;                      // 049e36
extern WORD EnemyLeadIn;                     // 049e38
extern WORD GameMode;                        // 049e3a CONTINUE/LEVELPLAY/MULTI
extern UDWORD TotalKills;                    // 049e3c
extern UDWORD GBKills;                       // 049e40
extern UBYTE WhichBombs;                     // 049e44 BM1|BM2|BM3
extern BOOL DoBeam;                          // 049e45
extern BOOL Strobe;                          // 049e46
extern BYTE StrobeVal1;                      // 049e47
extern BYTE StrobeVal2;                      // 049e48
extern BYTE StrobeColor1;                    // 049e49
extern BYTE StrobeColor2;                    // 049e4a
extern BYTE StrobeR1;                        // 049e4b
extern BYTE StrobeR2;                        // 049e4c
extern BYTE StrobeG1;                        // 049e4d
extern BYTE StrobeG2;                        // 049e4e
extern BYTE StrobeB1;                        // 049e4f
extern BYTE StrobeB2;                        // 049e50
extern WORD StrobeSound;                     // 049e52
extern BOOL Bomb2Sound;                      // 049e54
extern UWORD DetailLevel;                    // 049e56
extern WORD NEWxpos;                         // 049e58
extern WORD NEWypos;                         // 049e5a
extern WORD NEWrquad;                        // 049e5c
extern WORD NEWquadline;                     // 049e5e
extern WORD NEWrcolor;                       // 049e60
extern WORD NEWspr;                          // 049e62
extern WORD MOVquadline;                     // 049e64
extern WORD MOVmx;                           // 049e66
extern WORD MOVmy;                           // 049e68
extern WORD MOVcx;                           // 049e6a
extern WORD MOVcy;                           // 049e6c
extern WORD MOVanm;                          // 049e6e
extern WORD AppearCount;                     // 049e70
extern WORD HoldBack;                        // 049e72
extern WORD HoldLine;                        // 049e74
extern TUPDATE MAPUpdate[MAPSIZE+MAPWIDTH];  // 049e78
extern UBYTE buf1[307200];                   // 059a58 graphic update buffer
extern UBYTE buf2[307200];                   // 0a4a58 background buffer
extern UBYTE buf3[307200];                   // 0efa58 transition buffer
extern UWORD bankstart[5];                   // 13aa58
extern UDWORD Yoffset[480];                  // 13aa64
extern UDWORD Moffset[MAPHEIGHT];            // 13b1e4
extern SVGA Svga;                            // 13b25c
extern BOOL NET_Installed;                   // 13b2bc
extern DWORD NET_Game;                       // 13b2c0
extern BYTE NET_Name_Letter[20];             // 13b2c4
extern DWORD NET_Name_Sprite[20];            // 13b2d8
extern DWORD NET_Name_Posx[20];              // 13b328
extern BOOL NET_Logged_In;                   // 13b378
extern DWORD EVENT_AddBlock;                 // 13b37c
extern DWORD BlockAddAmount;                 // 13b380
extern DWORD BlockAddColor;                  // 13b384
extern DWORD EVENT_Bonus;                    // 13b388
extern DWORD EVENT_BlowUp;                   // 13b38c
extern DWORD EVENT_SpeedUp;                  // 13b390
extern DWORD SpeedUpDuration;                // 13b394
extern DWORD OldSpeed;                       // 13b398
extern BOOL EVENT_AddTarget;                 // 13b39c
extern BOOL EVENT_Pause;                     // 13b39d
extern DWORD NETSEQUENCE;                    // 13b3a0
extern DWORD NETSEQUENCECOUNT;               // 13b3a4
extern DWORD NETTARGETTYPE;                  // 13b3a8
extern UWORD Difficulty;                     // 13b3ac
extern UWORD LastDifficulty;                 // 13b3ae
extern WORD LastLevel;                       // 13b3b0
extern BYTE MemFree[12];                     // 13b3b4 char arrays are 4-aligned by Watcom 10 (2 bytes alignment before)
extern volatile UDWORD TimerCount;           // 13b3c0
extern HTIMER GameTimer;                     // 13b3c4
extern UDWORD CurrentTime;                   // 13b3c8 clock_t in ZOOP.OLD (Watcom: unsigned long)
extern UDWORD PauseTime;                     // 13b3cc clock_t in ZOOP.OLD (Watcom: unsigned long)
extern UDWORD GameTick;                      // 13b3d0
extern UDWORD GameClock;                     // 13b3d4
extern WORD PriSave[NUMSPRITES];            // 13b3d8 new; WORD per sprite, used only by 0x1522c; size from next global (guess)
extern DWORD MidSprite;                      // 13b568
extern DWORD JoyLastDir;                     // 13b56c no reference in the shipped code; placed by ZOOP.OLD order
extern DWORD JoyLastMov;                     // 13b570
extern UDWORD CircA[448*2];                  // 13b574 LoseSequence uses it as WORD tables
extern BOOL CheckUV;                         // 13c374

// ---- front end / lobby module ----
extern UWORD TitleCursor;                    // 13c3ac
extern UWORD OptionsCursor;                  // 13c3ae
extern UWORD DialSprite[9];                  // 13c3b0
extern UWORD DialPos[9];                     // 13c3c2
extern WORD  DialSelect;                     // 13c3d4
extern UBYTE MenuPal1[768];                  // 13c3d8 *1.pal normal
extern UBYTE MenuPal2[768];                  // 13c6d8 *2.pal lit
extern UBYTE MenuPal3[768];                  // 13c9d8 *3.pal glow
extern UBYTE *ScreenPal;                     // 13ccd8
extern HISCORE HiScores[5];                  // 13ccdc
extern HISCORE HiScoreSpare[5];              // 13cd68 never referenced
extern UBYTE PalPhase;                       // 13cdf4
extern PALGROUP PalGroup[16];                // 13cdf8
extern UBYTE MenuPal[768];                   // 13ce78
extern UBYTE *PalNormalP;                    // 13d178
extern UBYTE *PalGlowP;                      // 13d17c
extern UBYTE *PalLitP;                       // 13d180
extern DWORD LogoX[4], LogoY[4];             // 13d184 13d194
extern DWORD LogoTargetX[4], LogoTargetY[4]; // 13d1a4 13d1b4
extern DWORD LogoDirX[4], LogoDirY[4];       // 13d1c4 13d1d4
extern DWORD LogoSpeedX[4], LogoSpeedY[4];   // 13d1e4 13d1f4
extern ZOOPCONFIG ConfigBuf;                 // 13d204 ZOOP.SET image
extern DWORD NetWins[4];                     // 13d210
extern DWORD NetRank[4];                     // 13d220
extern BYTE  NetLine[36];                    // 13d230
extern DWORD NetSlot;                        // 13d254

// ---- network library ----
extern DWORD NET_Player_Type;                // 13d29c NET_GAME_PLAYER (4) or another type
extern BYTE NET_Player_Name[12];             // 13d2a0 size to next field
extern UWORD NET_Player_Level;               // 13d2ac
extern UWORD NET_Player_Springs;             // 13d2ae
extern UWORD NET_Player_Blocks;              // 13d2b0
extern UWORD NET_Player_Wins;                // 13d2b2
extern UDWORD NET_Player_Score;              // 13d2b4
extern DWORD NET_Player_Count;               // 13d2b8 decremented by tfunc while >0
extern UBYTE NET_Player_Event;               // 13d2c4 set with NET_Player_Value when NETCheckEvent() is TRUE
extern DWORD NET_Player_Value;               // 13d2c8

// ---- keyboard driver ----
extern volatile UBYTE KEY[128];                       // 13d4fc key down flags by scan code (KEYSetup clears 128)

//===========================================================================
// Not data globals, for reference:
//  0x427cc  6 bytes "     "  initialiser of a local char array in 0x13244
//  0x42e7c  40 spaces        initialiser of a local char array in 0x22c50
//  0x42ea8  "    "           initialiser of a local char array in 0x22cbc
//  0x13c375-0x13c3ab, 0x13d258-0x13d29b: not referenced by game code
//  0x1cf6c  (code object) jump table of the 256 gfxcomp8 run handlers
// Library-internal data (not declared): 0x42eb0.. AIL DOS helpers,
// 0x42ec3 JOYTime loop count, 0x13d2d0 network node table (4 x 0x3c),
// 0x13d3e0.. network packet/timers, 0x13d448-0x13d450 Svga bank function,
// 0x13d494/0x13d498 old int 9 vector.
//===========================================================================


//===========================================================================
// Sprite ids (zoopspr.h, not on the CD): GSprite[].id, the object number in
// ZOOP.OUT. Values from the code.
//===========================================================================

#define COLOR1          0           // the four enemy colours 0..3
#define COLOR4          3
#define PCOLOR1         4           // the player in each colour 4..7
#define PCOLOR4         7
#define BOMB1           8           // Proximity Bomb (names from the manual)
#define BOMB2           9           // Line Bomb
#define BOMB3           10          // Colour Bomb
#define EXPLODE         11          // id < EXPLODE: something on a line
#define COLORHIT1       12          // + enemy colour
#define STROBE          16
#define TRAIL           17
#define TWINKLE         18
#define LINEBONUS       19
#define DIGIT0          20          // the ten rolling panel digits 20..29
#define DIGIT9          29
#define SCORE100        30          // SCORE100 + multiplier - 1
#define BONUSB          38          // Bonus Spring lying on a line
#define BONUSO          39          // spring collected, in the panel
#define PAUSED          40
#define LIGHTBEAM       41
#define NETCROSS        50          // + target type (0 add blocks, 1 blow up, 2 speed up)
#define NETCROSSFLASH   53          // + target type
#define NETFONT         56

// SPRITE.dline
#define SPRLINE         1           // flying along a line (WorkoutLine)
#define SPRLINEKILL     2           // the same, removed at the end of the line

#define K_RETURN        K_ENTER     // keydefs.hpp name used by ZOOP.OLD

// Network player types (zoopnet.hpp)
#define NET_LOG_PLAYER  2           // Zoop() sets it when the game ends

// AIL_set_preference() numbers
#define DIG_HARDWARE_SAMPLE_RATE    1
#define DIG_LATENCY                 3
#define DIG_USE_STEREO              7
#define MDI_SEQUENCES               12

//===========================================================================
// DOS services: Watcom's headers, or the port's versions of them
//===========================================================================

#if defined(__WATCOMC__)
#include <i86.h>                    // int386, int386x, union REGS, delay
#include <conio.h>                  // inp, outp
#define PORT_IDLE()                 // the port shows the screen and reads input here
#define PORT_TEXTINPUT(on, x, y, w, h)  // the port shows a phone's on-screen keyboard here (for the text at x,y,w,h)
#define VGA_WINDOW  ((UBYTE *) 0xa0000)     // VESA bank window
#define BANK_COPY(i) 65536                  // bytes Copy2Svga copies to bank i
#define GLINE(n)    GLine[n]                // GLine[] indexed by a sprite's line (may be out of range)
#else
#include "compat.h"
#endif

// inline functions: the original is C++ (wpp386 inlines these); Watcom 10.0's
// C compiler has no inline keyword
#if defined(__cplusplus)
#define INLINE inline
#elif defined(__WATCOMC__) && __WATCOMC__ < 1100
#define INLINE
#else
#define INLINE __inline
#endif

//===========================================================================
// Main module (ZOOP.C)
//===========================================================================

void MemAvail(void);
void TimerSetup(void);
void TimerKill(void);
void WaitTimer(void);
void StartGameClock(void);
void SetPauseTime(void);
void ModifyGameClock(void);
UDWORD GetGameClock(void);
void FormatTime( UDWORD time, BYTE *t );
void BlackPal(void);
void SetPal(UBYTE *palette);
void SetForFadeOut(UWORD fadefrom,UWORD fadeto);
void CopyPal(UBYTE *palf,UBYTE *palt,UWORD f,UWORD t,UWORD s);
void FillPal( UBYTE *fp, UBYTE *tp, UWORD f, UWORD t, UWORD s );
void SetPalSeg(UBYTE *pal,UWORD f,UWORD t);
BOOL MorphPalStep(UBYTE st,UBYTE en,UWORD speed,UBYTE *palette);
void MorphPal(UBYTE st,UBYTE en,UWORD speed,UBYTE *palette);
void GMorphPal(UBYTE st,UBYTE en,UWORD speed,UBYTE *palette);
void Copy2Svga(UBYTE *buf);
void Copy2SvgaArea(UBYTE *buf);
void MAPUpdateSetup(void);
void MAPResetEdge(void);
void SPRITEResetAll(void);
UWORD SPRITEGetFree(void);
void SPRITEAnim(UWORD s,UWORD a,UWORD p);
void SPRITENewAnim(UWORD s,UWORD a,UWORD p);
void WorkoutLine(SPRITE *s,UWORD x1,UWORD y1,UWORD x2,UWORD y2);
void SpriteLine(SPRITE *s);
void SPRITEPrepare(void);
void BACKRefresh(void);
void BACKMapRefresh(void);
void SPRITEUpdate(void);
void SPRITEUpdateBuffer2(void);
void FONTImprint(void);
void MAPRefresh(void);
void NET_Update(void);
void GRAPHICUpdate(void);
void GRAPHICUpdateNoVr(void);
void GRAPHICUpdateNotVisible(void);
void PANELUpdate(void);
void FONTUpdate();
void GLineSetup();
void GSetup();
void NetSetName( DWORD x, BYTE *s );
void Net_Refresh_Names();
BOOL Net_Check_Won();
void KillHarmless( WORD i, UWORD l );
void MoveLine(UWORD l,WORD mx,WORD my,WORD cx,WORD cy,WORD anm);
void FindLineCount();
void FindNumBombs();
BOOL SelectLine( UWORD *q, UWORD *l );
void CreateStrobe( WORD xpos, WORD ypos );
void CreateEnemy();
void MonitorWalking();
void NewEnemy();
void NewInstantEnemy();
void EnemyAppear();
UWORD FirstOnLine(UWORD l);
UWORD LastOnLine(UWORD l);
UWORD CheckCollision(UWORD l,WORD xoff,WORD yoff);
BOOL GCheckGameOver();
void SetStar(WORD x,WORD y,WORD dx,WORD dy);
void Bonus5000();                       // a full column (5 shapes in one shot)
void Bonus10000();                      // a full row (8 shapes)
void ScoreFly(WORD x,WORD y);
BOOL CheckPause();
void Event_Pause();
void ExplodeBomb1(WORD sx,WORD sy);
void ExplodeBomb2(WORD cl);
void ExplodeBomb3(WORD q,WORD id);
void AddBlockToLine( DWORD rcolor, DWORD rquad, DWORD rline );
void NETShowReceived( DWORD Target );
void AddBlock( DWORD rcolor, DWORD nblocks );
void Event_AddBlock();
void RemoveStrobe();
void SpringSetup();
void DoSingleBonus();
void NETMergeTargets();
void NETChooseType();
void NETChooseSend();
void NETSendArrows( DWORD send );
void NETReceiveArrows( DWORD send );
void NETSendToPlayer();
void DoNetBonus();
void DoBlowUpBonus();
void DoAddTarget();
void Event_BlowUp();
void Event_AddTarget();
void Event_Bonus();
void DoSpeedUp();
void Event_SpeedUp();
void BonusRegister(UWORD x,UWORD y);
UWORD GPlayerCollision(void);
void JoystickResponse(UWORD *d, BOOL *f);
void MOUSEHide(void);
void MOUSEGet(WORD *Mx, WORD *My, UWORD *Mb);
void MouseResponse(UWORD *d, BOOL *f);
void KeyboardResponse(UWORD *d, BOOL *f);
void PlayerResponse(UWORD *d, BOOL *f);
void GControlPlayer(void);
void WinPlayer(void);
void KillPlayer(void);
void PadLeadingZeros(BYTE *s, UWORD l);
void ScoreTrack(void);
void KillsTrack(void);
void LevelsTrack(void);
void ScoreSetup(void);
void NetSpriteSetup(void);
void PlayerSetup(void);
void SetLevel(UWORD newlevel);
void CreateEnemyLeadIn(void);
void VertCopy(WORD x,WORD y,WORD w,WORD h,WORD bottom);
void HorzCopy(WORD x,WORD y,WORD w,WORD h);
void THorzCopy(WORD x,WORD y,WORD w);
void RectGrow(void);
void RectGrowFullScreen(void);
void ShuffleOff(void);
void NextLevelSequence(void);
void Net_Check_Message(void);
void PrepareToPlay(void);
void SetAdjustables(void);
void CreateCircleTable (DWORD xc, DWORD yc, DWORD r, WORD * table);
void LoseSequence(void);
void WinSequence(void);
void SetupJoystick(void);
void main(int argc, char *argv[]);

//===========================================================================
// Front end (0x1e5b0-0x23a13, front.c). Names are descriptive.
//===========================================================================

#define BIGFONT         42          // sprite of the big menu font: A-Z, 0-9, punctuation, 47 blank
#define K_BACKSPACE     0x0e

// NET_Player_Type values the lobby uses besides NET_GAME_PLAYER
#define NET_NO_PLAYER   0
#define NET_SPECTATOR   1           // guess: name; while the "slots taken" screen is up
#define NET_LOBBY       2           // guess: name; in the lobby, not yet playing

void SPal(BYTE i, BYTE r, BYTE g, BYTE b);                    // 10f8c main module
void LoadPalette(char *name, UBYTE *pal);                     // 1e5b0
void PalGroupInit(void);                                      // 1e5e4
void PalGroupNormal(DWORD g);                                 // 1e66c
void PalGroupLit(DWORD g);                                    // 1e6a4
void PalGroupPulse(DWORD g, UBYTE phase);                     // 1e6dc
void PalGroupFlash(DWORD g, UBYTE phase);                     // 1e840
void PalGroupCycle(void);                                     // 1ea58
void MenuGraphicUpdate(void);                                 // 1eb14
void LevelDialSetup(void);                                    // 1eb28
void LevelDialNext(void);                                     // 1ec34
void LevelDialPrev(void);                                     // 1edf0
void WaitEscFireEnter(void);                                  // 1efac (not called)
void LogoLetterPlace(DWORD x, DWORD y, WORD *cells, DWORD first, DWORD count); // 1efd4
void LogoPlace(void);                                         // 1f06c
void LogoMove(void);                                          // 1f23c
void ZoopLogo(void);                                          // 1f358
void BootUp(void);                                            // 1f5c8
void FillPalColor(UBYTE *pal, UBYTE r, UBYTE g, UBYTE b);     // 1f7b8
void FadeToColor(UBYTE r, UBYTE g, UBYTE b);                  // 1f7dc
void AudioScreen(void);                                       // 1f818
void DifficultyShow(void);                                    // 1ff84
void DifficultyShowNow(void);                                 // 1fffc
WORD PlayModeScreen(WORD mode);                               // 2007c
void ShowControl(void);                                       // 20474
WORD KeyFrame(UWORD key);                                     // 205e4
void ShowKeys(void);                                          // 20628
void KeyRedefine(WORD which);                                 // 206fc
void ReadConfig(void);                                        // 20988
void WriteConfig(void);                                       // 20a6c
UWORD KeyScreen(void);                                        // 20b00
UWORD OptionsScreen(void);                                    // 20dcc
void Options(void);                                           // 210b8
UWORD MainMenu(void);                                         // 21104
UWORD TitleSequence(void);                                    // 21634
WORD FontCharIndex(BYTE c);                                   // 2170c
void LoadHiScores(char *name);                                // 21730
void SaveHiScores(char *name);                                // 21958
WORD HiScoreInsert(UDWORD score);                             // 219a0
void FONTPrint(DWORD x, DWORD y, BYTE *s);                    // 21b14
void FONTPrintNoSpace(DWORD x, DWORD y, BYTE *s);             // 21d04
DWORD GetKeyChar(BYTE *c);                                    // 21ee8
void EnterName(BYTE *name, UWORD x, UWORD y, UWORD len);      // 221e0
void HiScoreEnterName(UWORD rank);                            // 225f0
UWORD HiScoreSequence(void);                                  // 22710
void NetMessage(BYTE *s);                                     // 22c50
void NetShowCountdown(DWORD n);                               // 22cbc
void NetEnterName(BYTE *name);                                // 22d50
void NetRankPlayers(void);                                    // 22dc4
void NetShowSelf(void);                                       // 22ec4
void NetShowNextPlayer(void);                                 // 230ac
void NetShowNextSlot(void);                                   // 232d0
BOOL NetSlotsTaken(void);                                     // 234e0
BOOL NetLobby(void);                                          // 235cc

#endif // ZOOP_H
