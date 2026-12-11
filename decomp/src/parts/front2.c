#include "zoop.h"

/*
 * Front end, second half: code 0x21104-0x23a13 (no surviving source).
 * Main menu, high score tables and name entry, the big menu font, and the
 * network lobby. Screen controls and the HISCCON.DAT/HISCLEV.DAT format are
 * in front2.notes.md.
 */

/* --- not in zoop.h yet --- */

// Sprite id of the big menu font (zoopspr.h is not on the CD)
#define BIGFONT         42          // guess: name; anims 0-25 A-Z, 26-35 0-9, 36.. punctuation, 47 blank

// More keyboard scan codes for KEY[]
#define K_BACKSPACE     0x0e

// NET_Player_Type values the lobby uses besides NET_GAME_PLAYER (zoopnet.hpp)
#define NET_NO_PLAYER   0
#define NET_SPECTATOR   1           // guess: name; set while the "slots taken" screen is up
#define NET_LOBBY       2           // guess: name; in the lobby, not yet playing

// Menu highlight slots: one per 16-colour band of the screen palette
// (colours 16*(n+1)..). The first-half worker owns them (0x1e5e4-0x1ea58);
// laid over g_13cdf0 here so this file links with zoop_data.c.
typedef struct
{
    UBYTE   lit;                    // +0 the item is selected: pulses
    UBYTE   first;                  // +1 first colour of the band
    UBYTE   unk_02;                 // +2
    UBYTE   hold;                   // +3 stays fully lit
    DWORD   glow;                   // +4 fades down by 4 once unlit
} MENUGLOW;
#define MenuGlow        ((MENUGLOW *)g_13cdf0[1])   // 13cdf8 [16]
#define MenuPulse       (g_13cdf0[0][4])            // 13cdf4 pulse level; 0xff restarts it

// Front end globals as named here (zoop.h names on the right)
#define LastMenuItem    g_13c3ac    // main menu cursor, kept between visits
#define ScreenPal       g_13c3d8    // xxx1.pal: the screen's palette
#define ScreenPal2      g_13c6d8    // xxx2.pal: items dimmed
#define ScreenPal3      g_13c9d8    // xxx3.pal: items lit
#define MenuPal         g_13ce78    // palette being shown, built from the three
#define FadePal         g_13ccd8    // palette the fades work on (holds GPalette)
#define HiScores        g_13ccdc    // the table of the current game mode
#define FontChars       g_42e4c     // "ABC..Z0123456789!+-.?{}[]#: " for name entry
#define NetWins         g_13d210    // lobby: wins, sorted
#define NetRank         g_13d220    // lobby: player numbers sorted with NetWins
#define NetLine         g_13d230    // lobby: text of one player line
#define NetSlot         g_13d254    // lobby: line refreshed next (0 = this machine)

// Main module (ZOOP.OLD names)
void  WaitTimer(void);                                          // 10e38
void  SPal(BYTE i, BYTE r, BYTE g, BYTE b);                     // 10f8c
void  SetForFadeOut(UWORD fadefrom, UWORD fadeto);              // 110fc
void  CopyPal(UBYTE *palf, UBYTE *palt, UWORD f, UWORD t, UWORD s); // 11130
void  MorphPal(UBYTE st, UBYTE en, UWORD speed, UBYTE *palette); // 113a4
void  Copy2Svga(UBYTE *buf);                                    // 11600
void  MAPUpdateSetup(void);                                     // 116d0
void  SPRITEResetAll(void);                                     // 11980
UWORD SPRITEGetFree(void);                                      // 119dc
void  SPRITENewAnim(UWORD s, UWORD a, UWORD p);                 // 11a90
void  NET_Update(void);                                         // 12848
void  GRAPHICUpdate(void);                                      // 12870
void  FONTUpdate(void);                                         // 12e14
void  PlayerResponse(UWORD *d, BOOL *f);                        // 17f60
void  RectGrowFullScreen(void);                                 // 1a09c

// Front end, first half (0x1e5b0-0x21104)
void  LoadPalette(char *name, UBYTE *pal);                      // 1e5b0 768 bytes
void  MenuGlowInit(void);                                       // 1e5e4
void  MenuGlowLight(DWORD n);                                   // 1e6a4 copies band n of ScreenPal3 to MenuPal
void  MenuGlowUpdate(void);                                     // 1ea58 one frame of the highlight pulse, SetPal(MenuPal)
void  FillPalette(UBYTE *pal, UBYTE r, UBYTE g, UBYTE b);       // 1f7b8 all 256 colours, then SetPal
void  FadeToColour(UBYTE r, UBYTE g, UBYTE b);                  // 1f7dc MorphPal to one colour
WORD  PlaySetup(UWORD levelplay);                               // 2007c conplay/levplay screen; 1 = play
void  ReadConfig(void);                                         // 20988
void  OptionsMenu(void);                                        // 210b8

// This range
UWORD MainMenu(void);
WORD  FontCharIndex(BYTE c);
void  FONTPrint(DWORD x, DWORD y, BYTE *s);
void  FONTPrintNoSpace(DWORD x, DWORD y, BYTE *s);
void  EnterName(BYTE *name, UWORD x, UWORD y, UWORD len);
BOOL  NetLobby(void);

// Watcom C run-time (i86.h)
void  delay(unsigned ms);                                       // 2bb12
/* --- end not in zoop.h --- */


//===========================================================================
// Main menu
//===========================================================================

// 0x21104 Main menu (gfx\player1.imx). Items 1-5 are palette bands 2-6:
// 1 continuous play, 2 level play, 3 network (the cursor skips it),
// 4 options, 5 quit, which asks yes (band 8) or no (band 7).
// Returns the item chosen, 9 for quit.
UWORD MainMenu(void)
{
    UWORD dir;
    WORD  wait;
    WORD  choice;
    BOOL  fire;
    WORD  sel;
    WORD  quit;
    WORD  i;

    SPRITEResetAll();
    LoadPalette("gfx\\player1.pal", ScreenPal);
    LoadPalette("gfx\\player2.pal", ScreenPal2);
    LoadPalette("gfx\\player3.pal", ScreenPal3);
    memcpy(buf2, buf1, 307200);
    memset(buf3, 0xfe, 307200);
    SPal(0xfe, ScreenPal[0], ScreenPal[1], ScreenPal[2]);
    RectGrowFullScreen();
    FadePal = (DWORD)GPalette;
    FillPalette(GPalette, ScreenPal[0], ScreenPal[1], ScreenPal[2]);
    PCXImageLoad(&BackPcx, "gfx\\player1.imx", buf1);
    memcpy(buf2, buf1, 307200);
    Copy2Svga(buf1);
    ReadConfig();
    MenuGlowInit();
    sel = LastMenuItem;
    MenuGlow[sel+1].lit = TRUE;
    MenuGlowLight(sel+1);
    MorphPal(0, 0xff, 4, MenuPal);
    NET_Logged_In = FALSE;
    choice = 0;
    wait = 0;
    while (choice == 0) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == 1) {
            MenuGlow[sel+1].lit = FALSE;
            MenuGlow[sel+1].glow = 0x7f;
            sel = 5;
            fire = TRUE;
        }
        if (fire == TRUE && sel == 5) {
            MenuGlow[sel+1].lit = FALSE;
            MenuGlow[sel+1].glow = 0x7f;
            // Show the yes/no bands
            CopyPal(ScreenPal, MenuPal, 0x40, 0x70, 16);
            CopyPal(ScreenPal, MenuPal, 0x40, 0x80, 16);
            CopyPal(ScreenPal, ScreenPal, 0x40, 0x70, 16);
            CopyPal(ScreenPal, ScreenPal, 0x40, 0x80, 16);
            quit = 1;
            SoundPlayQuiet(36);
            MenuGlow[quit+7].lit = TRUE;
            for (i = 0; i < 8; i++) {
                WaitTimer();                // PORT: frame wait
                MenuGlowUpdate();
            }
            while (KEY[K_ESC]) {            // PORT: busy-wait on the keyboard
                WaitTimer();
                MenuGlowUpdate();
            }
            PlayerResponse(&dir, &fire);
            if (KEY[K_ENTER]) fire = TRUE;
            while (fire != TRUE) {
                if (KEY[K_ESC] == 1) {
                    SoundPlayQuiet(36);
                    quit = 0;
                    break;
                }
                if (dir == PLAYERLEFT && quit == 0) {
                    MenuGlow[quit+7].lit = FALSE;
                    MenuGlow[quit+7].glow = 0x7f;
                    MenuPulse = 0xff;
                    quit = 1;
                    MenuGlow[quit+7].lit = TRUE;
                    SoundPlayQuiet(36);
                }
                if (dir == PLAYERRIGHT && quit == 1) {
                    MenuGlow[quit+7].lit = FALSE;
                    MenuGlow[quit+7].glow = 0x7f;
                    MenuPulse = 0xff;
                    quit = 0;
                    MenuGlow[quit+7].lit = TRUE;
                    SoundPlayQuiet(36);
                }
                PlayerResponse(&dir, &fire);
                if (KEY[K_ENTER]) fire = TRUE;
                WaitTimer();
                MenuGlowUpdate();
            }
            // Hide them again
            MenuGlow[7].lit = FALSE;
            MenuGlow[7].glow = 0;
            MenuGlow[8].lit = FALSE;
            MenuGlow[8].glow = 0;
            CopyPal(ScreenPal, MenuPal, 0x90, 0x70, 16);
            CopyPal(ScreenPal, MenuPal, 0x90, 0x80, 16);
            CopyPal(ScreenPal, ScreenPal, 0x90, 0x70, 16);
            CopyPal(ScreenPal, ScreenPal, 0x90, 0x80, 16);
            if (quit == 1) {
                choice = 9;
            } else {
                sel = 1;
                MenuGlow[sel+1].lit = TRUE;
                for (i = 0; i < 10; i++) {
                    WaitTimer();
                    MenuGlowUpdate();
                }
            }
        } else if (fire == TRUE) {
            choice = sel;
        }
        if (wait == 0) {
            if (dir == PLAYERUP && sel > 1) {
                SoundPlayQuiet(36);
                MenuGlow[sel+1].lit = FALSE;
                MenuGlow[sel+1].glow = 0x7f;
                if (sel == 4) sel--;        // network play is not offered
                sel--;
                MenuGlow[sel+1].lit = TRUE;
                MenuPulse = 0xff;
                wait = 8;
            }
            if (dir == PLAYERDOWN && sel < 5) {
                SoundPlayQuiet(36);
                MenuGlow[sel+1].lit = FALSE;
                MenuGlow[sel+1].glow = 0x7f;
                if (sel == 2) sel++;
                sel++;
                MenuPulse = 0xff;
                wait = 8;
                MenuGlow[sel+1].lit = TRUE;
            }
        } else {
            wait--;
        }
        WaitTimer();
        MenuGlowUpdate();
    }
    SoundPlayQuiet(36);
    LastMenuItem = sel;
    FadeToColour(ScreenPal[0], ScreenPal[1], ScreenPal[2]);
    return choice;
}

// 0x21634 Front end entry, called by Zoop() before each game. Sets GameMode;
// returns 9 to quit. A machine still logged in to a network game goes
// straight back to the lobby.
UWORD FrontEnd(void)
{
    UWORD choice;

    if (NET_Logged_In && NetLobby() == TRUE) {
        GameMode = MULTI;
        return 3;
    }
    choice = MainMenu();
    while (choice != 9) {
        if (choice == 4) OptionsMenu();
        if (choice == 2 && PlaySetup(1) == 1) {
            GameMode = LEVELPLAY;
            break;
        }
        if (choice == 1 && PlaySetup(0) == 1) {
            GameMode = CONTINUE;
            return choice;
        }
        if (choice == 3 && NetLobby() == TRUE) {
            GameMode = MULTI;
            return choice;
        }
        choice = MainMenu();
    }
    return choice;
}

// 0x2170c Position of c in FontChars, -1 if it is not there
WORD FontCharIndex(BYTE c)
{
    WORD i;

    for (i = 0; i < 48; i++) {
        if (c == FontChars[i]) return i;
    }
    return -1;
}


//===========================================================================
// High scores
//===========================================================================

// 0x21730 Load a high score table; an empty one if the file is missing
// PORT: file path (hisccon.dat / hisclev.dat in the current directory)
void LoadHiScores(char *name)
{
    FILE  *fp;
    UWORD i;

    fp = fopen(name, "rb");
    if (fp == NULL) {
        strcpy(HiScores[0].name, ".....");
        HiScores[0].unk_08 = 0;
        HiScores[0].unk_0c = 0;
        HiScores[0].unk_10 = 0;
        strcpy(HiScores[0].time, "0:00:00");
        strcpy(HiScores[1].name, ".....");
        HiScores[1].unk_08 = 0;
        HiScores[1].unk_0c = 0;
        HiScores[1].unk_10 = 0;
        strcpy(HiScores[1].time, "0:00:00");
        strcpy(HiScores[2].name, ".....");
        HiScores[2].unk_08 = 0;
        HiScores[2].unk_0c = 0;
        HiScores[2].unk_10 = 0;
        strcpy(HiScores[2].time, "0:00:00");
        strcpy(HiScores[3].name, ".....");
        HiScores[3].unk_08 = 0;
        HiScores[3].unk_0c = 0;
        HiScores[3].unk_10 = 0;
        strcpy(HiScores[3].time, "0:00:00");
        strcpy(HiScores[4].name, ".....");
        HiScores[4].unk_08 = 0;
        HiScores[4].unk_0c = 0;
        HiScores[4].unk_10 = 0;
        strcpy(HiScores[4].time, "0:00:00");
    } else {
        for (i = 0; i < 5; i++) fread(&HiScores[i], sizeof(HISCORE), 1, fp);
        fclose(fp);
    }
}

// 0x21958 Save the high score table
// PORT: file path
void SaveHiScores(char *name)
{
    FILE  *fp;
    UWORD i;

    fp = fopen(name, "wb");
    // BUG: fp is not checked; a read-only directory crashes in fwrite
    for (i = 0; i < 5; i++) fwrite(&HiScores[i], sizeof(HISCORE), 1, fp);
    fclose(fp);
}

// 0x219a0 Put the game just played into the table, with no name yet.
// Returns its place 0-4, or -1 if it did not make the table.
WORD HiScoreInsert(UDWORD score)
{
    WORD pos;
    WORD i;
    BOOL found;

    if (score < HiScores[4].unk_08) return -1;
    pos = -1;
    found = FALSE;
    i = 0;
    while (!found && i < 5) {
        if (score > HiScores[i].unk_08) {
            found = TRUE;
            pos = i;
        } else {
            i++;
        }
    }
    if (pos != -1) {
        if (pos == 4) {
            HiScores[pos].name[0] = 0;
            HiScores[pos].unk_08 = score;
            HiScores[pos].unk_10 = Level;
            HiScores[pos].unk_0c = TotalKills;
            strcpy(HiScores[pos].time, HiTime);
        } else {
            // Shift the rest down, writing the new entry at each step
            i = 3;
            do {
                memcpy(&HiScores[i+1], &HiScores[i], sizeof(HISCORE));
                HiScores[i].name[0] = 0;
                HiScores[i].unk_08 = score;
                HiScores[i].unk_10 = Level;
                HiScores[i].unk_0c = TotalKills;
                strcpy(HiScores[i].time, HiTime);
                i--;
            } while (i > pos - 1);
        }
    }
    return pos;
}


//===========================================================================
// Big menu font: one sprite per character, imprinted on the background
//===========================================================================

// 0x21b14 Print a string at x,y (16 pixels a character). The sprites are
// imprinted into the background and freed again (the first 156 of them).
void FONTPrint(DWORD x, DWORD y, BYTE *s)
{
    UWORD fs;
    UWORD i;

    while (*s != 0) {
        fs = SPRITEGetFree();
        GSprite[fs].active = TRUE;
        GSprite[fs].id = BIGFONT;
        GSprite[fs].x = x;
        GSprite[fs].y = y;
        if (*s >= 'A' && *s <= 'Z') SPRITENewAnim(fs, *s - 'A', 0);
        if (*s == ' ') SPRITENewAnim(fs, 47, 0);
        if (*s == '!') SPRITENewAnim(fs, 36, 0);
        if (*s == '+') SPRITENewAnim(fs, 37, 0);
        if (*s == '-') SPRITENewAnim(fs, 38, 0);
        if (*s == '.') SPRITENewAnim(fs, 39, 0);
        if (*s == '?') SPRITENewAnim(fs, 40, 0);
        if (*s == '{') SPRITENewAnim(fs, 41, 0);
        if (*s == '}') SPRITENewAnim(fs, 42, 0);
        if (*s == '[') SPRITENewAnim(fs, 43, 0);
        if (*s == ']') SPRITENewAnim(fs, 44, 0);
        if (*s == '#') SPRITENewAnim(fs, 45, 0);
        if (*s == ':') SPRITENewAnim(fs, 46, 0);
        if (*s >= '0' && *s <= '9') SPRITENewAnim(fs, (*s - '0') + 26, 0);
        if (*s == '&') SPRITENewAnim(fs, 39, 0);    // '&' marks an unset name letter: shown as '.'
        x += 16;
        s++;
    }
    FONTUpdate();
    for (i = 0; i < 156; i++) GSprite[i].active = FALSE;
}

// 0x21d04 Same, but spaces are skipped, leaving what is under them
void FONTPrintNoSpace(DWORD x, DWORD y, BYTE *s)
{
    UWORD fs;
    UWORD i;

    while (*s != 0) {
        if (*s != ' ') {
            fs = SPRITEGetFree();
            GSprite[fs].active = TRUE;
            GSprite[fs].id = BIGFONT;
            GSprite[fs].x = x;
            GSprite[fs].y = y;
            if (*s >= 'A' && *s <= 'Z') SPRITENewAnim(fs, *s - 'A', 0);
            if (*s == '!') SPRITENewAnim(fs, 36, 0);
            if (*s == '+') SPRITENewAnim(fs, 37, 0);
            if (*s == '-') SPRITENewAnim(fs, 38, 0);
            if (*s == '.') SPRITENewAnim(fs, 39, 0);
            if (*s == '?') SPRITENewAnim(fs, 40, 0);
            if (*s == '{') SPRITENewAnim(fs, 41, 0);
            if (*s == '}') SPRITENewAnim(fs, 42, 0);
            if (*s == '[') SPRITENewAnim(fs, 43, 0);
            if (*s == ']') SPRITENewAnim(fs, 44, 0);
            if (*s == '#') SPRITENewAnim(fs, 45, 0);
            if (*s == ':') SPRITENewAnim(fs, 46, 0);
            if (*s >= '0' && *s <= '9') SPRITENewAnim(fs, (*s - '0') + 26, 0);
            if (*s == '&') SPRITENewAnim(fs, 39, 0);
        }
        x += 16;
        s++;
    }
    FONTUpdate();
    for (i = 0; i < 156; i++) GSprite[i].active = FALSE;
}


//===========================================================================
// Name entry
//===========================================================================

// 0x21ee8 The first letter, digit or '.' key held down (space gives '.'
// too). c gets the character; returns its scan code, K_ENTER, or -1.
// PORT: reads KEY[] (US keyboard scan codes)
DWORD GetKeyChar(BYTE *c)
{
    c[1] = 0;
    c[0] = 0;
    if (KEY[K_ENTER] == 1) return K_ENTER;
    if (KEY[0x1e]) { c[0] = 'A'; return 0x1e; }
    if (KEY[0x30]) { c[0] = 'B'; return 0x30; }
    if (KEY[0x2e]) { c[0] = 'C'; return 0x2e; }
    if (KEY[0x20]) { c[0] = 'D'; return 0x20; }
    if (KEY[0x12]) { c[0] = 'E'; return 0x12; }
    if (KEY[0x21]) { c[0] = 'F'; return 0x21; }
    if (KEY[0x22]) { c[0] = 'G'; return 0x22; }
    if (KEY[0x23]) { c[0] = 'H'; return 0x23; }
    if (KEY[0x17]) { c[0] = 'I'; return 0x17; }
    if (KEY[0x24]) { c[0] = 'J'; return 0x24; }
    if (KEY[0x25]) { c[0] = 'K'; return 0x25; }
    if (KEY[0x26]) { c[0] = 'L'; return 0x26; }
    if (KEY[0x32]) { c[0] = 'M'; return 0x32; }
    if (KEY[0x31]) { c[0] = 'N'; return 0x31; }
    if (KEY[0x18]) { c[0] = 'O'; return 0x18; }
    if (KEY[0x19]) { c[0] = 'P'; return 0x19; }
    if (KEY[0x10]) { c[0] = 'Q'; return 0x10; }
    if (KEY[0x13]) { c[0] = 'R'; return 0x13; }
    if (KEY[0x1f]) { c[0] = 'S'; return 0x1f; }
    if (KEY[0x14]) { c[0] = 'T'; return 0x14; }
    if (KEY[0x16]) { c[0] = 'U'; return 0x16; }
    if (KEY[0x2f]) { c[0] = 'V'; return 0x2f; }
    if (KEY[0x11]) { c[0] = 'W'; return 0x11; }
    if (KEY[0x2d]) { c[0] = 'X'; return 0x2d; }
    if (KEY[0x15]) { c[0] = 'Y'; return 0x15; }
    if (KEY[0x2c]) { c[0] = 'Z'; return 0x2c; }
    if (KEY[0x0b]) { c[0] = '0'; return 0x0b; }
    if (KEY[0x02]) { c[0] = '1'; return 0x02; }
    if (KEY[0x03]) { c[0] = '2'; return 0x03; }
    if (KEY[0x04]) { c[0] = '3'; return 0x04; }
    if (KEY[0x05]) { c[0] = '4'; return 0x05; }
    if (KEY[0x06]) { c[0] = '5'; return 0x06; }
    if (KEY[0x07]) { c[0] = '6'; return 0x07; }
    if (KEY[0x08]) { c[0] = '7'; return 0x08; }
    if (KEY[0x09]) { c[0] = '8'; return 0x09; }
    if (KEY[0x0a]) { c[0] = '9'; return 0x0a; }
    if (KEY[0x34]) { c[0] = '.'; return 0x34; }
    if (KEY[0x39]) { c[0] = '.'; return 0x39; }    // space
    return -1;
}

// 0x221e0 Edit name (len characters, '&' = unset) in place at x,y until
// Enter or fire. Typing fills in and moves right; Backspace clears to the
// end; left/right move the cursor, up/down step through FontChars.
// The cursor letter blinks every 16 frames.
void EnterName(BYTE *name, UWORD x, UWORD y, UWORD len)
{
    BYTE  show[8];
    DWORD lastkey;
    DWORD last;
    BYTE  key[2];
    UWORD dir;
    WORD  wait;
    WORD  pos;
    BOOL  fire;
    DWORD blink;
    WORD  i;
    WORD  c;

    FONTPrint(x, y, name);
    blink = 0;
    key[0] = 0;
    key[1] = 0;
    wait = 0;
    pos = 0;
    PlayerResponse(&dir, &fire);
    if (KEY[K_ENTER]) fire = TRUE;
    last = len - 1;
    while (KEY[K_ENTER] != 1 && fire != TRUE) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        delay(4);                           // PORT: CRT delay
        NET_Update();
        lastkey = -1;
        if (KEY[K_BACKSPACE] == 1 && wait == 0) {
            wait = 12;
            if (pos > 0) {
                SoundPlayQuiet(36);
                pos--;
                for (i = pos; i < len; i++) name[i] = '&';
            }
        } else if (pos < len && wait == 0) {
            lastkey = GetKeyChar(key);
            if (key[0] != 0) {
                SoundPlayQuiet(36);
                name[pos] = key[0];
                pos++;
                wait = 1;
                if (pos > len - 1) pos = last;
            }
        }
        if (dir == PLAYERLEFT && pos > 0 && wait == 0) {
            SoundPlayQuiet(36);
            wait = 20;
            pos--;
        }
        // BUG: 4 instead of len-1 (all callers pass len 5)
        if (dir == PLAYERRIGHT && pos < 4 && wait == 0) {
            SoundPlayQuiet(36);
            wait = 20;
            pos++;
        }
        if (dir == PLAYERDOWN && wait == 0) {
            SoundPlayQuiet(36);
            wait = 12;
            if (name[pos] == '&') name[pos] = '0';
            c = FontCharIndex(name[pos]);
            name[pos] = (c > 0) ? FontChars[c-1] : FontChars[47];
        }
        if (dir == PLAYERUP && wait == 0) {
            SoundPlayQuiet(36);
            wait = 12;
            if (name[pos] == '&') name[pos] = ' ';
            c = FontCharIndex(name[pos]);
            name[pos] = (c < 47) ? FontChars[c+1] : FontChars[0];
        }
        if (wait > 0) wait--;

        strcpy(show, name);
        blink++;
        if (!(blink & 0x10) && dir != PLAYERUP && dir != PLAYERDOWN) {
            if (pos < 5) show[pos] = ' ';
            else show[pos-1] = ' ';
        }
        show[5] = 0;
        FONTPrint(x, y, show);
        if (lastkey != -1 && lastkey != K_ENTER) {
            FONTPrint(x, y, show);
            while (KEY[lastkey]) {          // PORT: busy-wait on the keyboard
                delay(4);
                strcpy(show, name);
                blink++;
                if (!(blink & 0x10) && dir != PLAYERUP && dir != PLAYERDOWN) {
                    if (pos < 5) show[pos] = ' ';
                    else show[pos-1] = ' ';
                }
                FONTPrint(x, y, show);
            }
        }
    }
    name[len] = 0;
}

// 0x225f0 Ask the name for a new high score in place rank and fill the entry
void HiScoreEnterName(UWORD rank)
{
    BYTE  name[8];
    UWORD y;
    WORD  i;

    strcpy(name, "&&&&&");
    y = rank * 64 + 128;
    EnterName(name, 64, y, 5);
    SoundPlayQuiet(36);
    name[6] = 0;                            // past the terminator EnterName wrote: harmless
    WaitTimer();
    FONTPrint(64, y, name);
    FONTPrint(64, y, name);
    strcpy(HiScores[rank].name, name);
    HiScores[rank].unk_08 = GScore;
    strcpy(HiScores[rank].time, HiTime);
    HiScores[rank].unk_10 = Level;
    HiScores[rank].unk_0c = TotalKills;
    for (i = 0; i < 10; i++) WaitTimer();
}

// 0x22710 High score screen after a game (gfx\conscor1.imx / levscor1.imx).
// Adds the game to the table, asks the name if it made it, then offers
// band 6 (returns 1, play again) or band 7 (returns 2, main menu; also Esc).
UWORD HiScoreScreen(void)
{
    BYTE  num[32];
    BYTE  digits[32];
    BYTE  field[32];
    UWORD i;
    WORD  rank;
    UWORD dir;
    UWORD y;
    BOOL  fire;
    WORD  start;
    UWORD j;
    WORD  sel;
    WORD  wait;
    WORD  done;

    LoadPalette("gfx\\conscor1.pal", ScreenPal);
    LoadPalette("gfx\\conscor2.pal", ScreenPal2);
    LoadPalette("gfx\\conscor3.pal", ScreenPal3);
    LoadHiScores(GameMode == LEVELPLAY ? "hisclev.dat" : "hisccon.dat");     // PORT: file path
    for (i = 0; i < 156; i++) {
        GSprite[i].active = FALSE;
        GSprite[i].update = FALSE;
        GSprite[i].id = 0;
        GSprite[i].dline = NOLINE;
    }
    PCXImageLoad(&BackPcx, GameMode == LEVELPLAY ? "gfx\\levscor1.imx" : "gfx\\conscor1.imx", buf1);
    Copy2Svga(buf1);
    memcpy(buf2, buf1, 307200);
    MenuGlowInit();
    MAPUpdateSetup();
    rank = HiScoreInsert(GScore);

    // Rows: name, score (7 digits), kills (5), time, level (2)
    y = 128;
    for (i = 0; i < 5; i++) {
        strcpy(num, "0000000");
        itoa(HiScores[i].unk_08, digits, 10);
        strcat(num, digits);
        start = strlen(num) - 7;
        if (start < 0) start = 0;
        for (j = 0; j < 7; j++) field[j] = num[start + j];
        field[j] = 0;
        FONTPrint(64, y, HiScores[i].name);
        FONTPrint(176, y, field);

        strcpy(num, "00000");
        itoa(HiScores[i].unk_0c, digits, 10);
        strcat(num, digits);
        start = strlen(num) - 5;
        if (start < 0) start = 0;
        for (j = 0; j < 5; j++) field[j] = num[start + j];
        field[j] = 0;
        FONTPrint(328, y, field);
        FONTPrint(440, y, HiScores[i].time);

        strcpy(num, "00");
        itoa((UWORD)HiScores[i].unk_10, digits, 10);
        strcat(num, digits);
        start = strlen(num) - 2;
        if (start < 0) start = 0;
        for (j = 0; j < 2; j++) field[j] = num[start + j];
        field[j] = 0;
        FONTPrint(584, y, field);
        y += 64;
    }
    FONTUpdate();
    MorphPal(0, 0xff, 4, BackPcx.palette);

    if (rank != -1) {
        HiScoreEnterName(rank);
        SaveHiScores(GameMode == LEVELPLAY ? "hisclev.dat" : "hisccon.dat"); // PORT: file path
    }

    FadePal = (DWORD)GPalette;
    CopyPal(ScreenPal, GPalette, 0, 0, 256);
    sel = 6;
    MenuGlow[sel].lit = TRUE;
    wait = 0;
    done = 0;
    while (done == 0) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == 1) done = 9;
        if (fire == TRUE) done = 1;
        if (wait == 0) {
            if (dir == PLAYERUP && sel > 6) {
                SoundPlayQuiet(36);
                MenuGlow[sel].lit = FALSE;
                MenuGlow[sel].glow = 0x7f;
                sel--;
                MenuGlow[sel].lit = TRUE;
                MenuPulse = 0xff;
                wait = 8;
            }
            if (dir == PLAYERDOWN && sel < 7) {
                SoundPlayQuiet(36);
                MenuGlow[sel].lit = FALSE;
                MenuGlow[sel].glow = 0x7f;
                sel++;
                MenuPulse = 0xff;
                MenuGlow[sel].lit = TRUE;
                wait = 8;
            }
        } else {
            wait--;
        }
        WaitTimer();
        MenuGlowUpdate();
    }
    SoundPlayQuiet(36);
    SetForFadeOut(0, 0xa0);
    MorphPal(0, 0xff, 4, APalette);
    if (done == 9) return 2;
    if (sel == 6) return 1;
    if (sel == 7) return 2;
    return 2;
}


//===========================================================================
// Network lobby (gfx\netplay1.imx)
//===========================================================================

// 0x22c50 Centre a message on the 40 column line at y 33
void NetMessage(BYTE *s)
{
    BYTE  line[41] = "                                        ";
    DWORD len;

    len = strlen(s);
    memcpy(&line[20 - len/2], s, len);
    FONTPrint(0, 33, line);
    FONTUpdate();
}

// 0x22cbc Show n right aligned in 4 columns at 560,33 (blank for 0)
void NetShowCountdown(DWORD n)
{
    BYTE  num[16];
    BYTE  show[6] = "    ";
    DWORD len;

    if (n) itoa(n, num, 10);
    else strcpy(num, show);
    len = strlen(num);
    memcpy(&show[4 - len], num, len);
    FONTPrint(560, 33, show);
    FONTUpdate();
}

// 0x22d50 Ask this machine's player name
void NetEnterName(BYTE *name)
{
    WORD i;

    EnterName(name, 64, 96, 5);
    SoundPlayQuiet(36);
    WaitTimer();
    FONTPrint(64, 96, name);
    FONTPrint(64, 96, name);
    for (i = 0; i < 10; i++) {
        WaitTimer();
        NET_Update();
    }
}

// 0x22dc4 Sort the wins of this machine and the 3 others, highest first,
// carrying the player numbers 1-4 along in NetRank
void NetRankPlayers(void)
{
    DWORD i;
    DWORD j;
    DWORD n;

    for (i = 0; i < 4; i++) NetWins[0] = -1;    // BUG: meant NetWins[i] (all four are set below anyway)
    NetWins[0] = (WORD)NET_Player_Wins;
    for (i = 0; i < 3; i++) {
        if (NETIsPlayer(i)) NetWins[i+1] = NETGetPlayerWins(i);
        else NetWins[i+1] = 0;
    }
    NetRank[0] = 1;
    NetRank[1] = 2;
    NetRank[2] = 3;
    NetRank[3] = 4;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            if (NetWins[j] < NetWins[j+1]) {
                n = NetWins[j+1];
                NetWins[j+1] = NetWins[j];
                NetWins[j] = n;
                n = NetRank[j];
                NetRank[j] = NetRank[j+1];
                NetRank[j+1] = n;
            }
        }
    }
    // Players tied with the leader
    n = 0;
    for (j = 1; j < 4; j++) {
        if (NetWins[0] == NetWins[j]) {
            n--;
            NetRank[j] += n;
        }
    }
}

// 0x22ec4 Lobby line 0: this machine's name, score, wins and NetRank[0]
// (columns 0, 9, 21, 31) at y 96
void NetShowSelf(void)
{
    BYTE  num[32];
    BYTE  digits[32];
    UWORD y;
    DWORD i;
    WORD  start;

    memset(NetLine, ' ', 34);
    NetLine[34] = 0;
    for (i = 0; NET_Player_Name[i] != 0; i++) NetLine[i] = NET_Player_Name[i];
    y = NetSlot * 64 + 96;
    if (NET_Player_Name[0] != 0) {
        strcpy(digits, "0000000");
        itoa(NET_Player_Score, num, 10);
        strcat(digits, num);
        start = strlen(digits) - 7;
        if (start < 0) start = 0;
        for (i = 0; i < 7; i++) NetLine[9 + i] = digits[start + i];
        strcpy(digits, "00");
        itoa((WORD)NET_Player_Wins, num, 10);
        strcat(digits, num);
        start = strlen(digits) - 2;
        if (start < 0) start = 0;
        for (i = 0; i < 2; i++) NetLine[21 + i] = digits[start + i];
        itoa(NetRank[0], num, 10);
        NetLine[29 + i] = num[0];           // i is 2 here: column 31
        FONTPrintNoSpace(64, y, NetLine);
    } else {
        FONTPrint(64, y, NetLine);
    }
    NetSlot++;
    if (NetSlot > 3) NetSlot = 0;
}

// 0x230ac Refresh the next lobby line: 0 is this machine, 1-3 the other
// nodes. One line a frame.
void NetShowNextPlayer(void)
{
    BYTE  num[32];
    BYTE  digits[32];
    UWORD y;
    DWORD i;
    WORD  start;
    BYTE  *name;

    memset(NetLine, ' ', 34);
    NetLine[34] = 0;
    NetRankPlayers();
    if (NetSlot == 0) {
        NetShowSelf();
        return;
    }
    y = NetSlot * 64 + 96;
    if (NETIsPlayer(NetSlot - 1)) {
        name = NETGetPlayerName(NetSlot - 1);
        for (i = 0; name[i] != 0; i++) NetLine[i] = name[i];
        if (name[0] != 0) {
            strcpy(digits, "0000000");
            itoa(NETGetPlayerScore(NetSlot - 1), num, 10);
            strcat(digits, num);
            start = strlen(digits) - 7;
            if (start < 0) start = 0;
            for (i = 0; i < 7; i++) NetLine[9 + i] = digits[start + i];
            strcpy(digits, "00");
            itoa(NETGetPlayerWins(NetSlot - 1), num, 10);
            strcat(digits, num);
            start = strlen(digits) - 2;
            if (start < 0) start = 0;
            for (i = 0; i < 2; i++) NetLine[21 + i] = digits[start + i];
            itoa(NetRank[NetSlot], num, 10);
            NetLine[29 + i] = num[0];
        }
        FONTPrintNoSpace(64, y, NetLine);
    } else {
        FONTPrint(64, y, NetLine);
    }
    NetSlot++;
    if (NetSlot > 3) NetSlot = 0;
}

// 0x232d0 Same for the "slots taken" screen: lines 0-3 are nodes 0-3
void NetShowNextSlot(void)
{
    BYTE  num[32];
    BYTE  digits[32];
    UWORD y;
    DWORD i;
    WORD  start;
    BYTE  *name;

    memset(NetLine, ' ', 34);
    NetLine[34] = 0;
    NetRankPlayers();
    y = NetSlot * 64 + 96;
    if (NETIsPlayer(NetSlot)) {
        name = NETGetPlayerName(NetSlot);
        for (i = 0; name[i] != 0; i++) NetLine[i] = name[i];
        if (name[0] != 0) {
            strcpy(digits, "0000000");
            itoa(NETGetPlayerScore(NetSlot), num, 10);
            strcat(digits, num);
            start = strlen(digits) - 7;
            if (start < 0) start = 0;
            for (i = 0; i < 7; i++) NetLine[9 + i] = digits[start + i];
            strcpy(digits, "00");
            itoa(NETGetPlayerWins(NetSlot), num, 10);
            strcat(digits, num);
            start = strlen(digits) - 2;
            if (start < 0) start = 0;
            for (i = 0; i < 2; i++) NetLine[21 + i] = digits[start + i];
            itoa(NetRank[NetSlot], num, 10);
            NetLine[29 + i] = num[0];
        }
        FONTPrintNoSpace(64, y, NetLine);
    } else {
        FONTPrint(64, y, NetLine);
    }
    NetSlot++;
    if (NetSlot > 3) NetSlot = 0;
}

// 0x234e0 All four nodes are in use: show who until Enter, fire or Esc
BOOL NetSlotsTaken(void)
{
    UWORD dir;
    BOOL  fire;

    NET_Player_Type = NET_SPECTATOR;
    NET_Player_Name[0] = 0;
    FadePal = (DWORD)GPalette;
    NetSlot = 0;
    CopyPal(ScreenPal, GPalette, 0, 0, 256);
    MenuGlow[2].lit = TRUE;
    NetMessage("ZOOP SLOTS TAKEN");
    for (;;) {
        NET_Update();
        NetShowNextSlot();
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == 1 || fire == TRUE) break;
        WaitTimer();
        MenuGlowUpdate();
    }
    SoundPlayQuiet(36);
    SetForFadeOut(0, 0xa0);
    MorphPal(0, 0xff, 4, APalette);
    NET_Player_Type = NET_NO_PLAYER;
    NET_Player_Score = 0;
    NET_Player_Wins = 0;
    return FALSE;
}

// 0x235cc Network lobby. Asks the player name once per session, then lists
// the players while this machine waits; band 3 (start, returns TRUE once
// another player is there and no game is running) or band 2 (leave, also
// Esc: returns FALSE and logs out).
BOOL NetLobby(void)
{
    BYTE  name[12];
    UWORD dir;
    BOOL  fire;
    WORD  done;
    WORD  sel;
    WORD  wait;
    UWORD i;

    if (!NET_Installed) return FALSE;
    NET_Player_Type = NET_NO_PLAYER;
    NET_Player_Score = 0;
    if (!NET_Logged_In) {
        NET_Player_Name[0] = 0;
        NET_Player_Wins = 0;
    }
    NetSlot = 0;
    LoadPalette("gfx\\netplay1.pal", ScreenPal);
    LoadPalette("gfx\\netplay2.pal", ScreenPal2);
    LoadPalette("gfx\\netplay3.pal", ScreenPal3);
    for (i = 0; i < 156; i++) {
        GSprite[i].active = FALSE;
        GSprite[i].update = FALSE;
        GSprite[i].id = 0;
        GSprite[i].dline = NOLINE;
    }
    PCXImageLoad(&BackPcx, "gfx\\netplay1.imx", buf1);
    Copy2Svga(buf1);
    memcpy(buf2, buf1, 307200);
    MAPUpdateSetup();
    NETClearNames();
    MenuGlowInit();
    MorphPal(0, 0xff, 4, BackPcx.palette);
    GameMode = MULTI;

    // Look for the other nodes quickly for a while
    NetMessage("SYNCHRONIZING PLAYERS");
    NET_Player_Type = NET_LOBBY;
    NETSetLookWait(2);
    NETSetPulseWait(1);
    for (i = 0; i < 128; i++) GRAPHICUpdate();
    NETSetLookWait(16);
    NETSetPulseWait(32);
    NetMessage("");

    if (NETIsPlayer(0) && NETIsPlayer(1) && NETIsPlayer(2) && NETIsPlayer(3)) {
        NetSlotsTaken();
        NET_Player_Type = NET_NO_PLAYER;
        return FALSE;
    }

    NET_Player_Type = NET_LOBBY;
    NET_Update();
    NetShowNextPlayer();
    if (!NET_Logged_In) {
        strcpy(name, ".....");
        NetEnterName(name);
        strcpy(NET_Player_Name, name);
    }
    NET_Logged_In = TRUE;
    FadePal = (DWORD)GPalette;
    CopyPal(ScreenPal, GPalette, 0, 0, 256);
    MenuGlow[3].lit = TRUE;
    sel = 2;
    done = 0;
    wait = 0;
    while (done == 0) {
        NET_Update();
        NetShowNextPlayer();
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == 1) {
            done = 9;
            break;
        }
        if (fire == TRUE) {
            if (sel == 3) {
                done = 9;
                break;
            }
            done = 1;
            if (!NETFindAnyPlayer()) {
                NetMessage("WAIT FOR OTHER PLAYERS");
                done = 0;
            }
            if (done == 1 && NETFindIdlePlayer()) {
                NetMessage("ZOOP GAME IN PROGRESS");
                done = 0;
            }
        }
        NetShowCountdown(NETMaxPlayerCount() / 60);
        if (wait == 0) {
            // sel 2 is band 3, sel 3 is band 2
            if (dir == PLAYERUP && sel > 2) {
                SoundPlayQuiet(36);
                sel--;
                MenuGlow[2].lit = FALSE;
                MenuGlow[3].lit = TRUE;
                MenuGlow[2].glow = 0x7f;
                MenuPulse = 0xff;
                wait = 8;
            }
            if (dir == PLAYERDOWN && sel < 3) {
                SoundPlayQuiet(36);
                sel++;
                MenuGlow[3].lit = FALSE;
                MenuPulse = 0xff;
                MenuGlow[3].glow = 0x7f;
                wait = 8;
                MenuGlow[2].lit = TRUE;
            }
        } else {
            wait--;
        }
        WaitTimer();
        MenuGlowUpdate();
    }
    // BUG: tests the cursor, not done: Esc with the cursor on start also
    // announces this machine as a game player for 32 frames
    if (sel == 2) {
        NET_Player_Type = NET_GAME_PLAYER;
        NET_Player_Count = 1800;
        for (i = 0; i < 32; i++) GRAPHICUpdate();
    }
    SoundPlayQuiet(36);
    SetForFadeOut(0, 0xa0);
    MorphPal(0, 0xff, 4, APalette);
    if (done == 9) {
        NET_Player_Type = NET_NO_PLAYER;
        NET_Player_Wins = 0;
        NET_Player_Score = 0;
        NET_Logged_In = FALSE;
        return FALSE;
    }
    return TRUE;
}
