#include "zoop.h"

/*
 * Front end: code 0x1e5b0-0x23a13. No source survives for it (ZOOP.OLD is
 * older than the front end), so every name here is descriptive.
 *
 * Title screen with the moving ZOOP logo, main menu, options (audio,
 * controls, keys), play mode screens with the level dial, high score tables
 * with name entry, the big menu font, and the IPX network lobby.
 * Screen controls, ZOOP.SET and HISCCON/HISCLEV.DAT are in notes/front.md.
 */

#define MENU_SOUND      36              // SoundPlayQuiet effect of the menu screens

//===========================================================================
// Data (BSS 0x13c3ac-0x13d258), in address order
//===========================================================================

UWORD TitleCursor;                      // 0x13c3ac main menu position, kept between visits
UWORD OptionsCursor;                    // 0x13c3ae options screen position
UWORD DialSprite[9];                    // 0x13c3b0 sprites of the level dial
UWORD DialPos[9];                       // 0x13c3c2 dial sprite position in DialPoints
WORD  DialSelect;                       // 0x13c3d4 dial sprite showing the selected level
UBYTE MenuPal1[768];                    // 0x13c3d8 *1.pal: normal
UBYTE MenuPal2[768];                    // 0x13c6d8 *2.pal: lit
UBYTE MenuPal3[768];                    // 0x13c9d8 *3.pal: glow
UBYTE *ScreenPal;                       // 0x13ccd8 set to GPalette, never read
HISCORE HiScores[5];                    // 0x13ccdc table of the current game mode
HISCORE HiScoreSpare[5];                // 0x13cd68 never referenced (guess: a second table)
UBYTE PalPhase;                         // 0x13cdf4 pulse phase, bit 7 = falling, 0xff restarts
PALGROUP PalGroup[16];                  // 0x13cdf8 one per 16-colour band of the menu palette
UBYTE MenuPal[768];                     // 0x13ce78 palette being shown, built from the three
UBYTE *PalNormalP;                      // 0x13d178 -> MenuPal1
UBYTE *PalGlowP;                        // 0x13d17c -> MenuPal3
UBYTE *PalLitP;                         // 0x13d180 -> MenuPal2
DWORD LogoX[4];                         // 0x13d184 ZOOP logo letters, 16.16
DWORD LogoY[4];                         // 0x13d194
DWORD LogoTargetX[4];                   // 0x13d1a4 pixels
DWORD LogoTargetY[4];                   // 0x13d1b4
DWORD LogoDirX[4];                      // 0x13d1c4 -1, 0 or 1 (16.16)
DWORD LogoDirY[4];                      // 0x13d1d4
DWORD LogoSpeedX[4];                    // 0x13d1e4
DWORD LogoSpeedY[4];                    // 0x13d1f4
ZOOPCONFIG ConfigBuf;                   // 0x13d204 ZOOP.SET image
DWORD NetWins[4];                       // 0x13d210 lobby: wins, sorted
DWORD NetRank[4];                       // 0x13d220 lobby: player numbers sorted with NetWins
BYTE  NetLine[36];                      // 0x13d230 lobby: text of one player line
DWORD NetSlot;                          // 0x13d254 lobby: line refreshed next (0 = this machine)

#define MENU_SOUND      36              // SoundPlayQuiet effect of the menu screens


// 0x1e5b0 reads a 768 byte palette file
void LoadPalette(char *name, UBYTE *pal)
{
    FILE *fp;

    fp = fopen(name, "rb");                 // PORT: file path; no NULL check
    fread(pal, 768, 1, fp);
    fclose(fp);
}

// 0x1e5e4
void PalGroupInit(void)
{
    DWORD i;

    for (i = 0; i < 16; i++) {
        PalGroup[i].Pulse = FALSE;
        PalGroup[i].ColorEnd = i*16 + 16;
        PalGroup[i].Lit = FALSE;
        PalGroup[i].Flash = 0;
    }
    PalPhase = 0;
    memcpy(MenuPal, MenuPal1, 768);
    PalGlowP = MenuPal3;
    PalNormalP = MenuPal1;
    PalLitP = MenuPal2;
}

// 0x1e66c
void PalGroupNormal(DWORD g)
{
    memcpy(&MenuPal[g*48], &PalNormalP[g*48], 48);
}

// 0x1e6a4
void PalGroupLit(DWORD g)
{
    memcpy(&MenuPal[g*48], &PalLitP[g*48], 48);
}

// 0x1e6dc moves a group from lit towards glow by phase/128; the first three
// colours twice as fast, the last one is always the glow colour
void PalGroupPulse(DWORD g, UBYTE phase)
{
    DWORD i, o, dr, dg, db;
    UBYTE r, gr, b;
    UBYTE nr, ng, nb;

    o = g*48;
    for (i = 0; i < 15; i++) {
        dr = (WORD)(PalGlowP[o]   - PalLitP[o])   * phase;
        dg = (WORD)(PalGlowP[o+1] - PalLitP[o+1]) * phase;
        db = (WORD)(PalGlowP[o+2] - PalLitP[o+2]) * phase;
        r  = dr / 128;
        gr = dg / 128;
        b  = db / 128;
        if (i < 3) {
            r *= 2;
            gr *= 2;
            b *= 2;
        }
        // BUG: unsigned clamp, a glow colour darker than the lit one wraps
        nr = PalLitP[o] + r;
        if (nr > PalGlowP[o]) nr = PalGlowP[o];
        ng = PalLitP[o+1] + gr;
        if (ng > PalGlowP[o+1]) ng = PalGlowP[o+1];
        nb = PalLitP[o+2] + b;
        if (nb > PalGlowP[o+2]) nb = PalGlowP[o+2];
        MenuPal[o] = nr;
        MenuPal[o+1] = ng;
        MenuPal[o+2] = nb;
        o += 3;
    }
    MenuPal[o]   = PalGlowP[o];
    MenuPal[o+1] = PalGlowP[o+1];
    MenuPal[o+2] = PalGlowP[o+2];
}

// 0x1e840 a lit group, or a group fading from lit back to normal (phase is
// passed by PalGroupCycle but not used)
void PalGroupFlash(DWORD g, UBYTE phase)
{
    DWORD i, o, dr, dg, db;
    UBYTE level;
    UBYTE nr, ng, nb;
    UBYTE r, gr, b;

    o = g*48;
    if (PalGroup[g].Lit) {
        memcpy(&MenuPal[o], &PalLitP[o], 48);
    }
    else {
        level = PalGroup[g].Flash;
        if (level != 0) {
            for (i = 0; i < 16; i++) {
                dr = (WORD)(PalLitP[o]   - PalNormalP[o])   * level;
                dg = (WORD)(PalLitP[o+1] - PalNormalP[o+1]) * level;
                db = (WORD)(PalLitP[o+2] - PalNormalP[o+2]) * level;
                r  = dr / 128;
                gr = dg / 128;
                b  = db / 128;
                // BUG: r/gr/b are unsigned, so the else branches only see 0;
                // darkening works through byte wraparound
                if (r <= 0) {
                    nr = PalNormalP[o] + r;
                    if (nr < PalNormalP[o]) nr = PalNormalP[o];
                }
                else {
                    nr = PalNormalP[o] + r;
                    if (nr > PalLitP[o]) nr = PalLitP[o];
                }
                if (gr <= 0) {
                    ng = PalNormalP[o+1] + gr;
                    if (ng < PalNormalP[o+1]) ng = PalNormalP[o+1];
                }
                else {
                    ng = PalNormalP[o+1] + gr;
                    if (ng > PalLitP[o+1]) ng = PalLitP[o+1];
                }
                if (b <= 0) {
                    nb = PalNormalP[o+2] + b;
                    if (nb < PalNormalP[o+2]) nb = PalNormalP[o+2];
                }
                else {
                    nb = PalNormalP[o+2] + b;
                    if (nb > PalLitP[o+2]) nb = PalLitP[o+2];
                }
                MenuPal[o+1] = ng;
                MenuPal[o+2] = nb;
                o += 3;
                MenuPal[o-3] = nr;
            }
            level -= 4;
            if (level >= 0x80) level = 0;
            PalGroup[g].Flash = level;
        }
    }
}

// 0x1ea58 once per frame on the menu screens: recolour all groups and
// advance the pulse (up 0..127, then down 255..128)
void PalGroupCycle(void)
{
    DWORD i;
    UBYTE phase, step;

    phase = PalPhase & 0x7f;
    for (i = 0; i < 16; i++) {
        if (PalGroup[i].Pulse) PalGroupPulse(i, phase);
        else PalGroupFlash(i, phase);
    }
    step = PulseStep[phase/4] * 2;
    if (PalPhase >= 0x80) {
        PalPhase -= step;
        if (PalPhase < 0x80) PalPhase = 0;
    }
    else {
        PalPhase += step;
        if (PalPhase >= 0x80) PalPhase = 0xff;
    }
    SetPal(MenuPal);
}

// 0x1eb14 GRAPHICUpdateNoVr of the menu screens
void MenuGraphicUpdate(void)
{
    MAPRefresh();
    SPRITEPrepare();
    BACKRefresh();
    SPRITEUpdate();
}

// 0x1eb28 nine level number sprites around the dial, the first one highlighted
void LevelDialSetup(void)
{
    UWORD i, s;
    WORD pos, anim;
    SPRITE *sp;

    DialSelect = 0;
    pos = 0;
    anim = 0;
    for (i = 0; i < 9; i++) {
        s = SPRITEGetFree();
        DialSprite[i] = s;
        DialPos[i] = pos & ~1;
        sp = &GSprite[s];
        sp->id = 0x2b;
        sp->oldx = 0;
        sp->oldy = 0;
        sp->xmov = 0;
        sp->ymov = 0;
        sp->x = DialPoints[pos][0];
        sp->y = DialPoints[pos][1];
        sp->active = TRUE;
        if (i == 0) {
            SPRITENewAnim(s, anim+9, 1);
            GSprite[s].forcedupdate = TRUE;
        }
        else SPRITENewAnim(s, anim, 1);
        anim--;
        if (anim < 0) anim = 8;
        pos += 40;
    }
    for (i = 0; i < 12; i++) {
        MenuGraphicUpdate();
        MenuGraphicUpdate();
    }
}

// 0x1ec34 turns the dial one step to the next level (right)
// Number animations: 0-8 normal, +9 highlighted, +18 un-highlighting
void LevelDialNext(void)
{
    WORD old, p;
    UWORD j, k, steps;
    SPRITE *sp;

    old = DialSelect;
    steps = 20;
    SPRITENewAnim(DialSprite[old], GSprite[DialSprite[old]].anim+9, 1);
    DialSelect--;
    if (DialSelect < 0) DialSelect = 8;
    SPRITENewAnim(DialSprite[DialSelect], GSprite[DialSprite[DialSelect]].anim+9, 1);
    for (k = 0; k < steps/2; k++) {
        for (j = 0; j < 9; j++) {
            sp = &GSprite[DialSprite[j]];
            p = DialPos[j] + 4;
            if (p > 359) p = 0;
            DialPos[j] = p;
            sp->x = DialPoints[p][0];
            sp->y = DialPoints[p][1];
            sp->forcedupdate = TRUE;
        }
        WaitTimer();
        MenuGraphicUpdate();
        PalGroupCycle();
    }
    SPRITENewAnim(DialSprite[old], GSprite[DialSprite[old]].anim-18, 1);
    WaitTimer();
    MenuGraphicUpdate();
    PalGroupCycle();
    Level++;
    if (Level > 9) Level = 1;
}

// 0x1edf0 turns the dial one step to the previous level (left)
void LevelDialPrev(void)
{
    WORD old, p;
    UWORD j, k, steps;
    SPRITE *sp;

    old = DialSelect;
    steps = 20;
    SPRITENewAnim(DialSprite[old], GSprite[DialSprite[old]].anim+9, 1);
    DialSelect++;
    if (DialSelect > 8) DialSelect = 0;
    SPRITENewAnim(DialSprite[DialSelect], GSprite[DialSprite[DialSelect]].anim+9, 1);
    for (k = 0; k < steps/2; k++) {
        for (j = 0; j < 9; j++) {
            sp = &GSprite[DialSprite[j]];
            p = DialPos[j] - 4;
            if (p < 0) p = 359;
            DialPos[j] = p;
            sp->x = DialPoints[p][0];
            sp->y = DialPoints[p][1];
            sp->forcedupdate = TRUE;
        }
        WaitTimer();
        MenuGraphicUpdate();
        PalGroupCycle();
    }
    SPRITENewAnim(DialSprite[old], GSprite[DialSprite[old]].anim-18, 1);
    WaitTimer();
    MenuGraphicUpdate();
    PalGroupCycle();
    Level--;
    if (Level < 1) Level = 9;
}

// 0x1efac waits for Esc, Ctrl or Enter. Never called.
void WaitEscFireEnter(void)
{
    while (KEY[K_ESC] != 1 && KEY[K_FIRE] != 1 && KEY[K_ENTER] != 1) PORT_IDLE();
}

// 0x1efd4 places the block sprites of one logo letter; blocks off screen are hidden
void LogoLetterPlace(DWORD x, DWORD y, WORD *cells, DWORD first, DWORD count)
{
    DWORD k, sx, sy;
    SPRITE *sp;

    for (k = 0; k < count; k++) {
        sp = &GSprite[first++];
        sx = x + cells[0]*32;
        sy = y + cells[1]*32;
        if (sx < 0 || sx > 607) sp->active = FALSE;
        if (sy < 0 || sy > 447) sp->active = FALSE;
        sp->x = sx;
        sp->y = sy;
        cells += 2;
    }
}

// 0x1f06c rebuilds the ZOOP logo sprites at the letters' current positions
void LogoPlace(void)
{
    UWORD s, i, first;

    SPRITEResetAll();
    s = 0;
    first = s;
    for (i = 0; i < 11; i++) {
        GSprite[s].active = TRUE;
        GSprite[s].id = 0x2c;
        SPRITENewAnim(s, i, 1);
        s++;
    }
    LogoLetterPlace(LogoX[0]>>16, LogoY[0]>>16, LogoCellsZ, first, 11);
    first = s;
    for (i = 0; i < 4; i++) {
        GSprite[s].active = TRUE;
        GSprite[s].id = 0x2d;
        SPRITENewAnim(s, i, 1);
        s++;
    }
    LogoLetterPlace(LogoX[1]>>16, LogoY[1]>>16, LogoCellsO1, first, 4);
    first = s;
    for (i = 0; i < 4; i++) {
        GSprite[s].active = TRUE;
        GSprite[s].id = 0x2e;
        SPRITENewAnim(s, i, 1);
        s++;
    }
    LogoLetterPlace(LogoX[2]>>16, LogoY[2]>>16, LogoCellsO2, first, 4);
    first = s;
    for (i = 0; i < 5; i++) {
        GSprite[s].active = TRUE;
        GSprite[s].id = 0x2f;
        SPRITENewAnim(s, i, 1);
        s++;
    }
    LogoLetterPlace(LogoX[3]>>16, LogoY[3]>>16, LogoCellsP, first, 5);
    MAPResetEdge();
}

// 0x1f23c moves the logo letters, decelerating, until they reach their targets
void LogoMove(void)
{
    DWORD i;

    for (i = 0; i < 4; i++) {
        LogoX[i] += LogoSpeedX[i] * (LogoDirX[i]>>16);
        LogoSpeedX[i] -= 0x4800;
        if (LogoSpeedX[i] < 0x4000) LogoSpeedX[i] = 0x4000;
        if (LogoDirX[i] < 0) {
            if ((LogoX[i]>>16) < LogoTargetX[i]) LogoX[i] = LogoTargetX[i] << 16;
        }
        else {
            if ((LogoX[i]>>16) > LogoTargetX[i]) LogoX[i] = LogoTargetX[i] << 16;
        }
        LogoY[i] += LogoSpeedY[i] * (LogoDirY[i]>>16);
        LogoSpeedY[i] -= 0x6800;
        if (LogoSpeedY[i] < 0x4000) LogoSpeedY[i] = 0x4000;
        if (LogoDirY[i] < 0) {
            if ((LogoY[i]>>16) < LogoTargetY[i]) LogoY[i] = LogoTargetY[i] << 16;
        }
        else {
            if ((LogoY[i]>>16) > LogoTargetY[i]) LogoY[i] = LogoTargetY[i] << 16;
        }
    }
}

// 0x1f358 the ZOOP logo flies together on zoopscr.imx; Esc, Ctrl or Enter skip
void ZoopLogo(void)
{
    UDWORD i;

    PCXImageLoad(&BackPcx, "gfx\\zoopscr.imx", buf1);     // PORT: file path
    memcpy(buf2, buf1, 307200);
    BlackPal();
    Copy2Svga(buf1);
    MorphPal(0, 255, 2, BackPcx.palette);

    // start positions: Z from the left, first O from the top, second O
    // from the bottom, P from the right
    LogoX[0] = -191*0x10000;
    LogoY[0] = 187*0x10000;
    LogoX[1] = 256*0x10000;
    LogoY[1] = 0;
    LogoX[2] = 329*0x10000;
    LogoY[2] = 430*0x10000;
    LogoX[3] = 754*0x10000;
    LogoY[3] = 214*0x10000;

    // Z
    LogoTargetX[0] = 166;
    LogoTargetY[0] = 187;
    LogoDirX[0] = 0x10000;
    LogoDirY[0] = 0;
    LogoSpeedX[0] = 14*0x10000;
    LogoSpeedY[0] = 0;

    // first O
    LogoTargetX[1] = 256;
    LogoTargetY[1] = 218;
    LogoDirX[1] = 0;
    LogoDirY[1] = 0x10000;
    LogoSpeedX[1] = 0;
    LogoSpeedY[1] = 13*0x10000;

    // second O
    LogoTargetX[2] = 329;
    LogoTargetY[2] = 210;
    LogoDirX[2] = 0;
    LogoDirY[2] = -0x10000;
    LogoSpeedX[2] = 0;
    LogoSpeedY[2] = 13*0x10000;

    // P
    LogoTargetX[3] = 397;
    LogoTargetY[3] = 214;
    LogoDirX[3] = -0x10000;
    LogoDirY[3] = 0;
    LogoSpeedX[3] = 14*0x10000;
    LogoSpeedY[3] = 0;

    for (i = 0; i < 70; i++) {
        if (KEY[K_ESC] || KEY[K_FIRE] || KEY[K_ENTER]) break;   // PORT: keyboard state
        GRAPHICUpdate();
        LogoPlace();
        LogoMove();
    }
    LogoPlace();
    GRAPHICUpdate();
    GRAPHICUpdate();

    GSprite[40].active = TRUE;
    GSprite[40].id = 0x31;
    GSprite[40].x = 460;
    GSprite[40].y = 204;
    GSprite[40].forcedupdate = TRUE;
    GSprite[40].walk = FALSE;
    GSprite[40].fly = FALSE;
    SPRITENewAnim(40, 0, 0);

    for (i = 0; i < 150; i++) {
        if (KEY[K_ESC] || KEY[K_FIRE] || KEY[K_ENTER]) break;   // PORT: keyboard state
        GRAPHICUpdate();
    }
    SetForFadeOut(0, 255);
    MorphPal(0, 255, 3, APalette);
    SPRITEResetAll();
}

// 0x1f5c8 copyright, Viacom and Hookstone screens, then the logo.
// Fire or Enter skips a screen; skipping Viacom also skips Hookstone.
void BootUp(void)
{
    UWORD i, dir;
    BOOL fire;

    TitleCursor = 1;
    OptionsCursor = 1;

    PCXImageLoad(&BackPcx, "gfx\\copyrigh.imx", buf1);    // PORT: file path
    BlackPal();
    Copy2Svga(buf1);
    MorphPal(0, 255, 2, BackPcx.palette);
    for (i = 0; i < 1500; i++) {
        WaitTimer();
        if (i > 50) {
            PlayerResponse(&dir, &fire);
            if (fire == TRUE || KEY[K_ENTER]) break;
        }
    }
    SetForFadeOut(0, 160);
    MorphPal(0, 255, 2, APalette);

    PCXImageLoad(&BackPcx, "gfx\\viacom.imx", buf1);      // PORT: file path
    BlackPal();
    Copy2Svga(buf1);
    MorphPal(0, 255, 2, BackPcx.palette);
    for (i = 0; i < 100; i++) {
        WaitTimer();
        PlayerResponse(&dir, &fire);
        if (fire == TRUE || KEY[K_ENTER]) break;
    }
    SetForFadeOut(0, 160);
    MorphPal(0, 255, 2, APalette);

    if (!fire && !KEY[K_ENTER]) {
        PCXImageLoad(&BackPcx, "gfx\\hookston.imx", buf1);    // PORT: file path
        BlackPal();
        Copy2Svga(buf1);
        MorphPal(0, 255, 2, BackPcx.palette);
        for (i = 0; i < 100; i++) {
            WaitTimer();
            PlayerResponse(&dir, &fire);
            if (fire == TRUE || KEY[K_ENTER]) break;
        }
        SetForFadeOut(0, 160);
        MorphPal(0, 255, 2, APalette);
    }

    ZoopLogo();
}

// 0x1f7b8 fills a palette with one colour and shows it
void FillPalColor(UBYTE *pal, UBYTE r, UBYTE g, UBYTE b)
{
    DWORD i;

    for (i = 0; i < 768; i += 3) {
        pal[i] = r;
        pal[i+1] = g;
        pal[i+2] = b;
    }
    SetPal(pal);
}

// 0x1f7dc fades the whole palette to one colour
void FadeToColor(UBYTE r, UBYTE g, UBYTE b)
{
    UBYTE pal[768];
    DWORD i;

    for (i = 0; i < 768; i += 3) {
        pal[i] = r;
        pal[i+1] = g;
        pal[i+2] = b;
    }
    MorphPal(0, 255, 4, pal);
}

// 0x1f818 audio setup. Cursor 1 = effects (group 2 on, 3 off), 6 = music
// (group 4 off, 5 on), 7 = exit; groups 1, 6, 7 are the row labels.
// Up/Down move, Left/Right switch, Fire/Enter on exit or Esc leave and save zoop.set.
void AudioScreen(void)
{
    FILE *fp;
    WORD cursor, delay, exit;
    UWORD dir;
    BOOL fire, moved;

    SPRITEResetAll();
    LoadPalette("gfx\\audio1.pal", MenuPal1);             // PORT: file paths
    LoadPalette("gfx\\audio2.pal", MenuPal2);
    LoadPalette("gfx\\audio3.pal", MenuPal3);
    memcpy(buf2, buf1, 307200);
    memset(buf3, 0xfe, 307200);
    SPal(0xfe, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    RectGrowFullScreen();
    ScreenPal = GPalette;
    FillPalColor(GPalette, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    PCXImageLoad(&BackPcx, "gfx\\audio1.imx", buf1);
    memcpy(buf2, buf1, 307200);
    Copy2Svga(buf1);
    ReadConfig();
    PalGroupInit();

    if (SoundFx == TRUE) {
        PalGroup[3].Pulse = FALSE;
        PalGroup[3].Flash = 0;
        PalGroup[2].Pulse = TRUE;
        PalGroupLit(2);
    }
    else {
        PalGroup[2].Pulse = FALSE;
        PalGroup[2].Flash = 0;
        PalGroup[3].Pulse = TRUE;
        PalGroupLit(3);
    }
    if (SoundMusic == TRUE) {
        PalGroup[4].Pulse = FALSE;
        PalGroup[4].Flash = 0;
        PalGroup[5].Pulse = FALSE;
        PalGroup[5].Flash = 0;
        PalGroupLit(5);
    }
    else {
        PalGroup[5].Pulse = FALSE;
        PalGroup[5].Flash = 0;
        PalGroup[4].Pulse = FALSE;
        PalGroup[4].Flash = 0;
        PalGroupLit(4);
    }
    PalGroup[1].Pulse = TRUE;
    cursor = 1;
    MorphPal(0, 255, 4, MenuPal);

    delay = 0;
    exit = 0;
    while (exit == 0) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == TRUE) exit = 9;
        if (fire == TRUE && cursor == 7) exit = 1;

        if (delay == 0) {
            moved = FALSE;
            if (dir == PLAYERUP && cursor > 1) {
                SoundPlayQuiet(MENU_SOUND);
                PalGroup[cursor].Pulse = FALSE;
                PalGroup[cursor].Flash = 0x7f;
                cursor--;
                if (cursor > 1 && cursor < 6) cursor = 1;
                PalPhase = 0xff;
                PalGroup[cursor].Pulse = TRUE;
                delay = 8;
                moved = TRUE;
            }
            if (dir == PLAYERDOWN && cursor < 7) {
                SoundPlayQuiet(MENU_SOUND);
                PalGroup[cursor].Pulse = FALSE;
                PalGroup[cursor].Flash = 0x7f;
                cursor++;
                if (cursor > 1 && cursor < 5) cursor = 6;
                PalPhase = 0xff;
                PalGroup[cursor].Pulse = TRUE;
                delay = 8;
                moved = TRUE;
            }
            // the row with the cursor pulses its current setting, the others show it lit
            if (moved) {
                switch (cursor) {
                case 1:
                    if (SoundMusic == TRUE) {
                        PalGroup[4].Pulse = FALSE;
                        PalGroup[4].Flash = 0;
                        PalGroupNormal(4);
                        PalGroup[5].Pulse = FALSE;
                        PalGroup[5].Flash = 0;
                        PalGroupLit(5);
                    }
                    else {
                        PalGroup[5].Pulse = FALSE;
                        PalGroup[5].Flash = 0;
                        PalGroupNormal(5);
                        PalGroup[4].Pulse = FALSE;
                        PalGroup[4].Flash = 0;
                        PalGroupLit(4);
                    }
                    if (SoundFx == TRUE) {
                        PalGroup[3].Pulse = FALSE;
                        PalGroup[3].Flash = 0;
                        PalGroupNormal(3);
                        PalGroup[2].Pulse = TRUE;
                    }
                    else {
                        PalGroup[2].Pulse = FALSE;
                        PalGroup[2].Flash = 0;
                        PalGroupNormal(2);
                        PalGroup[3].Pulse = TRUE;
                    }
                    break;
                case 6:
                    if (SoundFx == TRUE) {
                        PalGroup[3].Pulse = FALSE;
                        PalGroup[3].Flash = 0;
                        PalGroupNormal(3);
                        PalGroup[2].Pulse = FALSE;
                        PalGroup[2].Flash = 0;
                        PalGroupLit(2);
                    }
                    else {
                        PalGroup[2].Pulse = FALSE;
                        PalGroup[2].Flash = 0;
                        PalGroupNormal(2);
                        PalGroup[3].Pulse = FALSE;
                        PalGroup[3].Flash = 0;
                        PalGroupLit(3);
                    }
                    if (SoundMusic == TRUE) {
                        PalGroup[4].Pulse = FALSE;
                        PalGroup[4].Flash = 0;
                        PalGroupNormal(4);
                        PalGroup[5].Pulse = TRUE;
                    }
                    else {
                        PalGroup[5].Pulse = FALSE;
                        PalGroup[5].Flash = 0;
                        PalGroupNormal(5);
                        PalGroup[4].Pulse = TRUE;
                    }
                    break;
                case 7:
                    if (SoundFx == TRUE) {
                        PalGroup[3].Pulse = FALSE;
                        PalGroup[3].Flash = 0;
                        PalGroupNormal(3);
                        PalGroup[2].Pulse = FALSE;
                        PalGroup[2].Flash = 0;
                        PalGroupLit(2);
                    }
                    else {
                        PalGroup[2].Pulse = FALSE;
                        PalGroup[2].Flash = 0;
                        PalGroupNormal(2);
                        PalGroup[3].Pulse = FALSE;
                        PalGroup[3].Flash = 0;
                        PalGroupLit(3);
                    }
                    if (SoundMusic == TRUE) {
                        PalGroup[4].Pulse = FALSE;
                        PalGroup[4].Flash = 0;
                        PalGroupNormal(4);
                        PalGroup[5].Pulse = FALSE;
                        PalGroup[5].Flash = 0;
                        PalGroupLit(5);
                    }
                    else {
                        PalGroup[5].Pulse = FALSE;
                        PalGroup[5].Flash = 0;
                        PalGroupNormal(5);
                        PalGroup[4].Pulse = FALSE;
                        PalGroup[4].Flash = 0;
                        PalGroupLit(4);
                    }
                    break;
                }
            }
            if (dir == PLAYERLEFT) {
                SoundPlayQuiet(MENU_SOUND);
                delay = 8;
                if (cursor == 6 && SoundMusic == TRUE) {
                    SoundMusic = FALSE;
                    PalGroup[5].Pulse = FALSE;
                    PalGroup[5].Flash = 0;
                    PalGroupNormal(5);
                    PalGroup[4].Pulse = TRUE;
                    MusicEnd();
                }
                if (cursor == 1 && SoundFx == FALSE) {
                    PalGroup[3].Flash = 0;
                    PalGroup[3].Pulse = FALSE;
                    PalGroupNormal(3);
                    PalGroup[2].Pulse = TRUE;
                    SoundFx = TRUE;
                }
            }
            if (dir == PLAYERRIGHT) {
                SoundPlayQuiet(MENU_SOUND);
                delay = 8;
                if (cursor == 6 && SoundMusic == FALSE) {
                    PalGroup[4].Pulse = FALSE;
                    PalGroup[4].Flash = 0;
                    PalGroupNormal(4);
                    PalGroup[5].Pulse = TRUE;
                    SoundMusic = TRUE;
                    MusicPlay(28);
                }
                if (cursor == 1 && SoundFx == TRUE) {
                    PalGroup[2].Pulse = FALSE;
                    PalGroup[2].Flash = 0;
                    PalGroupNormal(2);
                    PalGroup[3].Pulse = TRUE;
                    SoundFx = FALSE;
                }
            }
        }
        else delay--;
        WaitTimer();
        PalGroupCycle();
    }
    SoundPlayQuiet(MENU_SOUND);
    // WriteConfig(), written out here as in the original
    fp = fopen("zoop.set", "wb");               // PORT: file path; no NULL check
    ConfigBuf.AuxInput = AuxInput;
    ConfigBuf.Key_Down = Key_Down;
    ConfigBuf.Key_Up = Key_Up;
    ConfigBuf.Key_Left = Key_Left;
    ConfigBuf.Key_Right = Key_Right;
    ConfigBuf.Key_Fire = Key_Fire;
    ConfigBuf.Key_Pause = Key_Pause;
    ConfigBuf.SoundFx = SoundFx;
    ConfigBuf.SoundMusic = SoundMusic;
    fwrite(&ConfigBuf, 1, sizeof(ZOOPCONFIG), fp);
    fclose(fp);
    FadeToColor(MenuPal1[0], MenuPal1[1], MenuPal1[2]);
}

// 0x1ff84 the five difficulty bars (groups 3-7): up to Difficulty lit on the
// next PalGroupCycle, the rest normal
void DifficultyShow(void)
{
    UWORD i;

    for (i = 0; i < 5; i++) {
        if (i < Difficulty) {
            PalGroup[i+3].Pulse = FALSE;
            PalGroup[i+3].Lit = TRUE;
        }
        else {
            PalGroup[i+3].Pulse = FALSE;
            PalGroup[i+3].Flash = 0;
            PalGroup[i+3].Lit = FALSE;
            memcpy(&MenuPal[(i+3)*48], &MenuPal1[(i+3)*48], 48);
        }
    }
}

// 0x1fffc the same, lit at once
void DifficultyShowNow(void)
{
    UWORD i;

    for (i = 0; i < 5; i++) {
        if (i < Difficulty) {
            PalGroup[i+3].Pulse = FALSE;
            PalGroup[i+3].Lit = TRUE;
            PalGroupLit(i+3);
        }
        else {
            PalGroup[i+3].Pulse = FALSE;
            PalGroup[i+3].Flash = 0;
            PalGroup[i+3].Lit = FALSE;
            memcpy(&MenuPal[(i+3)*48], &MenuPal1[(i+3)*48], 48);
        }
    }
}

// 0x2007c level play (mode LEVELPLAY) or continuous play setup: cursor 1 =
// starting level on the dial (Left/Right turn it, held), 2 = difficulty 1-5
// (Left/Right). Fire/Enter returns 1 (play), Esc 9.
WORD PlayModeScreen(WORD mode)
{
    WORD cursor, delay, exit;
    UWORD dir;
    BOOL fire, moved;

    SPRITEResetAll();
    if (mode == LEVELPLAY) {
        LoadPalette("gfx\\levplay1.pal", MenuPal1);       // PORT: file paths
        LoadPalette("gfx\\levplay2.pal", MenuPal2);
        LoadPalette("gfx\\levplay3.pal", MenuPal3);
    }
    else {
        LoadPalette("gfx\\conplay1.pal", MenuPal1);
        LoadPalette("gfx\\conplay2.pal", MenuPal2);
        LoadPalette("gfx\\conplay3.pal", MenuPal3);
    }
    memcpy(buf2, buf1, 307200);
    memset(buf3, 0xfe, 307200);
    SPal(0xfe, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    RectGrowFullScreen();
    ScreenPal = GPalette;
    FillPalColor(GPalette, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    if (mode == LEVELPLAY) PCXImageLoad(&BackPcx, "gfx\\levplay1.imx", buf1);
    else PCXImageLoad(&BackPcx, "gfx\\conplay1.imx", buf1);
    PalGroupInit();
    memcpy(buf2, buf1, 307200);
    Copy2Svga(buf1);
    LevelDialSetup();
    PalGroup[1].Pulse = TRUE;
    PalGroupLit(1);
    DifficultyShowNow();
    cursor = 1;
    MorphPal(0, 255, 4, MenuPal);

    Level = 1;
    delay = 0;
    exit = 0;
    while (exit == 0) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == TRUE) exit = 9;
        if (fire == TRUE) exit = 1;

        if (delay == 0) {
            moved = FALSE;
            if (dir == PLAYERUP && cursor > 1) {
                PalGroup[cursor].Pulse = FALSE;
                PalGroup[cursor].Flash = 0x7f;
                cursor--;
                PalPhase = 0xff;
                PalGroup[cursor].Pulse = TRUE;
                delay = 8;
                moved = TRUE;
            }
            if (dir == PLAYERDOWN && cursor < 2) {
                PalGroup[cursor].Pulse = FALSE;
                PalGroup[cursor].Flash = 0x7f;
                cursor++;
                PalPhase = 0xff;
                PalGroup[cursor].Pulse = TRUE;
                delay = 8;
                moved = TRUE;
            }
            if (moved) {
                if (cursor == 2) PalGroup[Difficulty+2].Pulse = TRUE;
                if (cursor == 1) DifficultyShow();
            }
            if (dir == PLAYERLEFT) {
                delay = 8;
                if (cursor == 1) {
                    while (dir == PLAYERLEFT) {     // PORT: polls input, each step waits frames
                        LevelDialPrev();
                        PlayerResponse(&dir, &fire);
                        if (KEY[K_ENTER]) fire = TRUE;
                    }
                }
                if (cursor == 2 && Difficulty > 1) {
                    SoundPlayQuiet(MENU_SOUND);
                    Difficulty--;
                    DifficultyShow();
                    PalGroup[Difficulty+2].Pulse = TRUE;
                }
            }
            if (dir == PLAYERRIGHT) {
                delay = 8;
                if (cursor == 1) {
                    while (dir == PLAYERRIGHT) {    // PORT: polls input, each step waits frames
                        LevelDialNext();
                        PlayerResponse(&dir, &fire);
                        if (KEY[K_ENTER]) fire = TRUE;
                    }
                }
                if (cursor == 2 && Difficulty < 5) {
                    SoundPlayQuiet(MENU_SOUND);
                    Difficulty++;
                    DifficultyShow();
                    PalGroup[Difficulty+2].Pulse = TRUE;
                }
            }
        }
        else delay--;
        WaitTimer();
        PalGroupCycle();
    }
    SoundPlayQuiet(MENU_SOUND);
    LastLevel = Level;
    LastDifficulty = Difficulty;
    FadeToColor(MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    return exit;
}

// 0x20474 lights the selected control type (colours 112 keyboard,
// 113 joystick, 114 mouse); mouse falls back to keyboard without a mouse
void ShowControl(void)
{
    UWORD c;

    c = 112;
    if (AuxInput == CONTROL_MOUSE && !MouseFound) AuxInput = CONTROL_KEYBOARD;
    switch (AuxInput) {
    case CONTROL_KEYBOARD:
        CopyPal(MenuPal2, MenuPal, c, c, 1);
        CopyPal(MenuPal1, MenuPal, c+1, c+1, 1);
        CopyPal(MenuPal1, MenuPal, c+2, c+2, 1);
        break;
    case CONTROL_JOYSTICK:
        CopyPal(MenuPal1, MenuPal, c, c, 1);
        CopyPal(MenuPal2, MenuPal, c+1, c+1, 1);
        CopyPal(MenuPal1, MenuPal, c+2, c+2, 1);
        break;
    case CONTROL_MOUSE:
        CopyPal(MenuPal1, MenuPal, c, c, 1);
        CopyPal(MenuPal1, MenuPal, c+1, c+1, 1);
        CopyPal(MenuPal2, MenuPal, c+2, c+2, 1);
        break;
    }
    SetPalSeg(MenuPal, c, c+4);
}

// 0x205e4 key sprite frame of a scan code: 0-53 KeyScanCodes, 54 = Pause key, -1 = none
WORD KeyFrame(UWORD key)
{
    DWORD i;

    if (key == 0xff) return 54;
    for (i = 0; i < 54; i++) {
        if (key == KeyScanCodes[i]) return i;
    }
    return -1;
}

// 0x20628 the six key sprites of the key screen
void ShowKeys(void)
{
    SPRITENewAnim(0, KeyFrame(Key_Up), 0);
    SPRITENewAnim(1, KeyFrame(Key_Down), 0);
    SPRITENewAnim(2, KeyFrame(Key_Left), 0);
    SPRITENewAnim(3, KeyFrame(Key_Right), 0);
    SPRITENewAnim(4, KeyFrame(Key_Fire), 0);
    SPRITENewAnim(5, KeyFrame(Key_Pause), 0);
    MenuGraphicUpdate();
    MenuGraphicUpdate();
}

// 0x206fc sets key 1-6 (up, down, left, right, fire, pause) to the lowest key
// held, if it is not used by another one; P is only allowed for pause.
// (0x206e4 is its jump table.)
void KeyRedefine(WORD which)
{
    DWORD key, i;

    key = -1;
    for (i = 0; i < 100; i++) {                 // PORT: keyboard state
        if (KEY[i]) {
            key = i;
            break;
        }
    }
    if (key == -1) return;
    if (KEY[0x1d] && KEY[0x45]) key = 0xff;     // the Pause key sends Ctrl + NumLock
    if (KeyFrame(key) == -1) return;

    switch (which) {
    case 1:
        if (Key_Down != key && Key_Left != key && Key_Right != key &&
            Key_Fire != key && Key_Pause != key && key != K_PAUSE) Key_Up = key;
        break;
    case 2:
        if (Key_Up != key && Key_Left != key && Key_Right != key &&
            Key_Fire != key && Key_Pause != key && key != K_PAUSE) Key_Down = key;
        break;
    case 3:
        if (Key_Down != key && Key_Up != key && Key_Right != key &&
            Key_Fire != key && Key_Pause != key && key != K_PAUSE) Key_Left = key;
        break;
    case 4:
        if (Key_Down != key && Key_Up != key && Key_Left != key &&
            Key_Fire != key && Key_Pause != key && key != K_PAUSE) Key_Right = key;
        break;
    case 5:
        if (Key_Down != key && Key_Up != key && Key_Left != key &&
            Key_Right != key && Key_Pause != key && key != K_PAUSE) Key_Fire = key;
        break;
    case 6:
        if (Key_Down != key && Key_Up != key && Key_Left != key &&
            Key_Right != key && Key_Fire != key) Key_Pause = key;
        break;
    }
    ShowKeys();
}

// 0x20988 loads zoop.set, or the defaults if there is none
void ReadConfig(void)
{
    FILE *fp;

    fp = fopen("zoop.set", "rb");               // PORT: file path
    if (fp == NULL) {
        AuxInput = CONTROL_KEYBOARD;
        Key_Down = 0x2c;
        Key_Up = 0x1e;
        Key_Left = 0x33;
        Key_Right = 0x34;
        Key_Fire = 0x1d;
        Key_Pause = 0x19;
        SoundFx = TRUE;
        SoundMusic = TRUE;
        return;
    }
    fread(&ConfigBuf, 1, sizeof(ZOOPCONFIG), fp);
    AuxInput = ConfigBuf.AuxInput;
    Key_Down = ConfigBuf.Key_Down;
    Key_Up = ConfigBuf.Key_Up;
    Key_Left = ConfigBuf.Key_Left;
    Key_Right = ConfigBuf.Key_Right;
    Key_Fire = ConfigBuf.Key_Fire;
    Key_Pause = ConfigBuf.Key_Pause;
    SoundFx = ConfigBuf.SoundFx;
    SoundMusic = ConfigBuf.SoundMusic;
    fclose(fp);
}

// 0x20a6c
void WriteConfig(void)
{
    FILE *fp;

    fp = fopen("zoop.set", "wb");               // PORT: file path; no NULL check
    ConfigBuf.AuxInput = AuxInput;
    ConfigBuf.Key_Down = Key_Down;
    ConfigBuf.Key_Up = Key_Up;
    ConfigBuf.Key_Left = Key_Left;
    ConfigBuf.Key_Right = Key_Right;
    ConfigBuf.Key_Fire = Key_Fire;
    ConfigBuf.Key_Pause = Key_Pause;
    ConfigBuf.SoundFx = SoundFx;
    ConfigBuf.SoundMusic = SoundMusic;
    fwrite(&ConfigBuf, 1, sizeof(ZOOPCONFIG), fp);
    fclose(fp);
}

// 0x20b00 key setup: cursor 1-6 = up, down, left, right, fire, pause, 7 = exit.
// Up/Down move (so the cursor keys can't be assigned to up/down), any other
// key held is assigned to the row. Fire/Enter on exit returns 7, Esc 9.
UWORD KeyScreen(void)
{
    WORD i, cursor, delay, exit;
    UWORD dir;
    BOOL fire;

    SPRITEResetAll();
    LoadPalette("gfx\\key1.pal", MenuPal1);               // PORT: file paths
    LoadPalette("gfx\\key2.pal", MenuPal2);
    LoadPalette("gfx\\key3.pal", MenuPal3);
    memcpy(buf2, buf1, 307200);
    memset(buf3, 0xfe, 307200);
    SPal(0xfe, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    RectGrowFullScreen();
    ScreenPal = GPalette;
    FillPalColor(GPalette, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    PCXImageLoad(&BackPcx, "gfx\\key1.imx", buf1);
    memcpy(buf2, buf1, 307200);
    Copy2Svga(buf1);
    for (i = 0; i < 6; i++) {
        GSprite[i].active = TRUE;
        GSprite[i].id = 0x30;
        GSprite[i].forcedupdate = TRUE;
        GSprite[i].x = 384;
        GSprite[i].y = 88 + i*56;
    }
    ShowKeys();
    PalGroupInit();
    PalGroup[1].Pulse = TRUE;
    PalGroupLit(1);
    cursor = 1;
    MorphPal(0, 255, 4, MenuPal);

    delay = 0;
    exit = 0;
    while (exit == 0) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == TRUE) exit = 9;
        if (fire == TRUE && cursor == 7) exit = cursor;

        if (delay == 0) {
            if (dir == PLAYERUP && cursor > 1) {
                SoundPlayQuiet(MENU_SOUND);
                PalGroup[cursor].Pulse = FALSE;
                PalGroup[cursor].Flash = 0x7f;
                cursor--;
                PalPhase = 0xff;
                PalGroup[cursor].Pulse = TRUE;
                delay = 8;
            }
            if (dir == PLAYERDOWN && cursor < 7) {
                SoundPlayQuiet(MENU_SOUND);
                PalGroup[cursor].Pulse = FALSE;
                PalGroup[cursor].Flash = 0x7f;
                cursor++;
                PalPhase = 0xff;
                PalGroup[cursor].Pulse = TRUE;
                delay = 8;
            }
            if (cursor < 7 && dir != PLAYERDOWN && dir != PLAYERUP) {
                KeyRedefine(cursor);
                ShowKeys();
            }
        }
        else delay--;
        WaitTimer();
        PalGroupCycle();
    }
    SoundPlayQuiet(MENU_SOUND);
    FadeToColor(MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    return exit;
}

// 0x20dcc options: cursor 1 = audio, 2 = keys, 3 = joystick, 4 = mouse,
// 5 = exit (groups cursor+1). Fire/Enter on audio/keys/exit returns 1/2/5,
// on joystick/mouse selects the control type; Esc returns 9.
UWORD OptionsScreen(void)
{
    WORD cursor, delay, exit;
    UWORD dir;
    BOOL fire;

    SPRITEResetAll();
    LoadPalette("gfx\\options1.pal", MenuPal1);           // PORT: file paths
    LoadPalette("gfx\\options2.pal", MenuPal2);
    LoadPalette("gfx\\options3.pal", MenuPal3);
    memcpy(buf2, buf1, 307200);
    memset(buf3, 0xfe, 307200);
    SPal(0xfe, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    RectGrowFullScreen();
    ScreenPal = GPalette;
    FillPalColor(GPalette, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    PCXImageLoad(&BackPcx, "gfx\\options1.imx", buf1);
    memcpy(buf2, buf1, 307200);
    Copy2Svga(buf1);
    PalGroupInit();
    cursor = OptionsCursor;
    PalGroup[cursor+1].Pulse = TRUE;
    PalGroupLit(cursor+1);
    ShowControl();
    MorphPal(0, 255, 4, MenuPal);

    delay = 0;
    exit = 0;
    while (exit == 0) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == TRUE) exit = 9;
        if (fire == TRUE && (cursor == 5 || cursor == 1)) exit = cursor;
        if (fire == TRUE && cursor == 2) {
            exit = 2;
            delay = 8;
        }
        if (fire == TRUE && cursor == 3) {
            if (AuxInput != CONTROL_JOYSTICK) {
                AuxInput = CONTROL_JOYSTICK;
                ShowControl();
            }
            delay = 8;
        }
        if (fire == TRUE && cursor == 4 && MouseFound) {
            if (AuxInput != CONTROL_MOUSE) {
                AuxInput = CONTROL_MOUSE;
                ShowControl();
            }
            delay = 8;
        }

        if (delay == 0) {
            if (dir == PLAYERUP && cursor > 1) {
                SoundPlayQuiet(MENU_SOUND);
                PalGroup[cursor+1].Pulse = FALSE;
                PalGroup[cursor+1].Flash = 0x7f;
                cursor--;
                PalPhase = 0xff;
                PalGroup[cursor+1].Pulse = TRUE;
                delay = 8;
            }
            if (dir == PLAYERDOWN && cursor < 5) {
                SoundPlayQuiet(MENU_SOUND);
                PalGroup[cursor+1].Pulse = FALSE;
                PalGroup[cursor+1].Flash = 0x7f;
                cursor++;
                PalPhase = 0xff;
                PalGroup[cursor+1].Pulse = TRUE;
                delay = 8;
            }
        }
        else delay--;
        WaitTimer();
        PalGroupCycle();
    }
    SoundPlayQuiet(MENU_SOUND);
    OptionsCursor = cursor;
    FadeToColor(MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    return exit;
}

// 0x210b8 the options menu from the title screen; saves zoop.set on leaving
void Options(void)
{
    UWORD r;

    ReadConfig();
    r = OptionsScreen();
    while (r != 5 && r != 9) {
        switch (r) {
        case 1:
            AudioScreen();
            break;
        case 2:
            KeyScreen();
            AuxInput = CONTROL_KEYBOARD;
            break;
        }
        r = OptionsScreen();
    }
    WriteConfig();
}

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
    LoadPalette("gfx\\player1.pal", MenuPal1);
    LoadPalette("gfx\\player2.pal", MenuPal2);
    LoadPalette("gfx\\player3.pal", MenuPal3);
    memcpy(buf2, buf1, 307200);
    memset(buf3, 0xfe, 307200);
    SPal(0xfe, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    RectGrowFullScreen();
    ScreenPal = GPalette;
    FillPalColor(GPalette, MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    PCXImageLoad(&BackPcx, "gfx\\player1.imx", buf1);
    memcpy(buf2, buf1, 307200);
    Copy2Svga(buf1);
    ReadConfig();
    PalGroupInit();
    sel = TitleCursor;
    PalGroup[sel+1].Pulse = TRUE;
    PalGroupLit(sel+1);
    MorphPal(0, 0xff, 4, MenuPal);
    NET_Logged_In = FALSE;
    wait = 0;
    choice = 0;
    while (choice == 0) {
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == 1) {
            PalGroup[sel+1].Pulse = FALSE;
            PalGroup[sel+1].Flash = 0x7f;
            sel = 5;
            fire = TRUE;
        }
        if (fire == TRUE && sel == 5) {
            PalGroup[sel+1].Pulse = FALSE;
            PalGroup[sel+1].Flash = 0x7f;
            // Show the yes/no bands
            CopyPal(MenuPal1, MenuPal, 0x40, 0x70, 16);
            CopyPal(MenuPal1, MenuPal, 0x40, 0x80, 16);
            CopyPal(MenuPal1, MenuPal1, 0x40, 0x70, 16);
            CopyPal(MenuPal1, MenuPal1, 0x40, 0x80, 16);
            quit = 1;
            SoundPlayQuiet(36);
            PalGroup[quit+7].Pulse = TRUE;
            for (i = 0; i < 8; i++) {
                WaitTimer();                // PORT: frame wait
                PalGroupCycle();
            }
            while (KEY[K_ESC]) {            // PORT: busy-wait on the keyboard
                WaitTimer();
                PalGroupCycle();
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
                    PalGroup[quit+7].Pulse = FALSE;
                    PalGroup[quit+7].Flash = 0x7f;
                    PalPhase = 0xff;
                    quit = 1;
                    PalGroup[quit+7].Pulse = TRUE;
                    SoundPlayQuiet(36);
                }
                if (dir == PLAYERRIGHT && quit == 1) {
                    PalGroup[quit+7].Pulse = FALSE;
                    PalGroup[quit+7].Flash = 0x7f;
                    PalPhase = 0xff;
                    quit = 0;
                    PalGroup[quit+7].Pulse = TRUE;
                    SoundPlayQuiet(36);
                }
                PlayerResponse(&dir, &fire);
                if (KEY[K_ENTER]) fire = TRUE;
                WaitTimer();
                PalGroupCycle();
            }
            // Hide them again
            PalGroup[7].Pulse = FALSE;
            PalGroup[7].Flash = 0;
            PalGroup[8].Pulse = FALSE;
            PalGroup[8].Flash = 0;
            CopyPal(MenuPal1, MenuPal, 0x90, 0x70, 16);
            CopyPal(MenuPal1, MenuPal, 0x90, 0x80, 16);
            CopyPal(MenuPal1, MenuPal1, 0x90, 0x70, 16);
            CopyPal(MenuPal1, MenuPal1, 0x90, 0x80, 16);
            if (quit == 1) {
                choice = 9;
            } else {
                sel = 1;
                PalGroup[sel+1].Pulse = TRUE;
                for (i = 0; i < 10; i++) {
                    WaitTimer();
                    PalGroupCycle();
                }
            }
        } else if (fire == TRUE) {
            choice = sel;
        }
        if (wait == 0) {
            if (dir == PLAYERUP && sel > 1) {
                SoundPlayQuiet(36);
                PalGroup[sel+1].Pulse = FALSE;
                PalGroup[sel+1].Flash = 0x7f;
                if (sel == 4) sel--;        // network play is not offered
                sel--;
                PalPhase = 0xff;
                PalGroup[sel+1].Pulse = TRUE;
                wait = 8;
            }
            if (dir == PLAYERDOWN && sel < 5) {
                SoundPlayQuiet(36);
                PalGroup[sel+1].Pulse = FALSE;
                PalGroup[sel+1].Flash = 0x7f;
                if (sel == 2) sel++;
                sel++;
                PalPhase = 0xff;
                PalGroup[sel+1].Pulse = TRUE;
                wait = 8;
            }
        } else {
            wait--;
        }
        WaitTimer();
        PalGroupCycle();
    }
    SoundPlayQuiet(36);
    TitleCursor = sel;
    FadeToColor(MenuPal1[0], MenuPal1[1], MenuPal1[2]);
    return choice;
}

// 0x21634 Front end entry, called by Zoop() before each game. Sets GameMode;
// returns 9 to quit. A machine still logged in to a network game goes
// straight back to the lobby.
UWORD TitleSequence(void)
{
    UWORD choice;

    if (NET_Logged_In && NetLobby() == TRUE) {
        GameMode = MULTI;
        return 3;
    }
    choice = MainMenu();
    while (choice != 9) {
        if (choice == 4) Options();
        if (choice == 2 && PlayModeScreen(1) == 1) {
            GameMode = LEVELPLAY;
            break;
        }
        if (choice == 1 && PlayModeScreen(0) == 1) {
            GameMode = CONTINUE;
            break;
        }
        if (choice == 3 && NetLobby() == TRUE) {
            GameMode = MULTI;
            break;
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
        HiScores[0].score = 0;
        HiScores[0].level = 0;
        HiScores[0].kills = 0;
        strcpy(HiScores[0].time, "0:00:00");
        strcpy(HiScores[1].name, ".....");
        HiScores[1].score = 0;
        HiScores[1].level = 0;
        HiScores[1].kills = 0;
        strcpy(HiScores[1].time, "0:00:00");
        strcpy(HiScores[2].name, ".....");
        HiScores[2].score = 0;
        HiScores[2].level = 0;
        HiScores[2].kills = 0;
        strcpy(HiScores[2].time, "0:00:00");
        strcpy(HiScores[3].name, ".....");
        HiScores[3].score = 0;
        HiScores[3].level = 0;
        HiScores[3].kills = 0;
        strcpy(HiScores[3].time, "0:00:00");
        strcpy(HiScores[4].name, ".....");
        HiScores[4].score = 0;
        HiScores[4].level = 0;
        HiScores[4].kills = 0;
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
    // the original doesn't check fp and crashes in fwrite when the file can't be written
    if (fp == NULL) return;                 // PORT: fix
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

    if (score < HiScores[4].score) return -1;
    pos = -1;
    found = FALSE;
    i = 0;
    while (found == FALSE && i < 5) {
        if (score > HiScores[i].score) {
            found = TRUE;
            pos = i;
        } else {
            i++;
        }
    }
    if (pos != -1) {
        if (pos == 4) {
            HiScores[pos].name[0] = 0;
            HiScores[pos].score = score;
            HiScores[pos].level = Level;
            HiScores[pos].kills = TotalKills;
            strcpy(HiScores[pos].time, HiTime);
        } else {
            // Shift the rest down, writing the new entry at each step
            i = 3;
            do {
                memcpy(&HiScores[i+1], &HiScores[i], sizeof(HISCORE));
                HiScores[i].name[0] = 0;
                HiScores[i].score = score;
                HiScores[i].level = Level;
                HiScores[i].kills = TotalKills;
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
    UWORD i, fs;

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
    WORD  last;
    BYTE  key[2];
    UWORD dir;
    WORD  wait;
    WORD  pos;
    BOOL  fire;
    DWORD blink;
    WORD  i;
    WORD  c;

    FONTPrint(x, y, name);
    PORT_TEXTINPUT(1, x, y, len * 16, 32);
    key[0] = 0;
    key[1] = 0;
    pos = 0;
    last = len - 1;
    PlayerResponse(&dir, &fire);
    if (KEY[K_ENTER]) fire = TRUE;
    blink = 0;
    wait = 0;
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
            blink = 0;
            if (name[pos] == '&') name[pos] = '0';
            c = FontCharIndex(name[pos]);
            if (c > 0) name[pos] = FontChars[c-1];
            else name[pos] = FontChars[47];
        }
        if (dir == PLAYERUP && wait == 0) {
            SoundPlayQuiet(36);
            wait = 12;
            blink = 0;
            if (name[pos] == '&') name[pos] = ' ';
            c = FontCharIndex(name[pos]);
            if (c < 47) name[pos] = FontChars[c+1];
            else name[pos] = FontChars[0];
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
    PORT_TEXTINPUT(0, 0, 0, 0, 0);
    name[len] = 0;
}

// 0x225f0 Ask the name for a new high score in place rank and fill the entry
void HiScoreEnterName(UWORD rank)
{
    BYTE  name[8];
    UWORD y;
    WORD  i;

    y = rank * 64 + 128;
    strcpy(name, "&&&&&");
    EnterName(name, 64, y, 5);
    SoundPlayQuiet(36);
    name[6] = 0;                            // past the terminator EnterName wrote: harmless
    WaitTimer();
    FONTPrint(64, y, name);
    FONTPrint(64, y, name);
    strcpy(HiScores[rank].name, name);
    HiScores[rank].score = GScore;
    strcpy(HiScores[rank].time, HiTime);
    HiScores[rank].level = Level;
    HiScores[rank].kills = TotalKills;
    for (i = 0; i < 10; i++) WaitTimer();
}

// 0x22710 High score screen after a game (gfx\conscor1.imx / levscor1.imx).
// Adds the game to the table, asks the name if it made it, then offers
// band 6 (returns 1, play again) or band 7 (returns 2, main menu; also Esc).
UWORD HiScoreSequence(void)
{
    UWORD i;
    SPRITE *sp;
    WORD  rank;
    UWORD y;
    BOOL  fire;
    WORD  sel;
    WORD  wait;
    WORD  done;

    LoadPalette("gfx\\conscor1.pal", MenuPal1);
    LoadPalette("gfx\\conscor2.pal", MenuPal2);
    LoadPalette("gfx\\conscor3.pal", MenuPal3);
    LoadHiScores(GameMode == LEVELPLAY ? "hisclev.dat" : "hisccon.dat");     // PORT: file path
    sp = GSprite;
    for (i = 0; i < 156; i++) {
        sp->active = FALSE;
        sp->update = FALSE;
        sp->id = 0;
        sp->dline = NOLINE;
        sp++;
    }
    if (GameMode == LEVELPLAY) PCXImageLoad(&BackPcx, "gfx\\levscor1.imx", buf1);
    else PCXImageLoad(&BackPcx, "gfx\\conscor1.imx", buf1);
    Copy2Svga(buf1);
    memcpy(buf2, buf1, 307200);
    PalGroupInit();
    MAPUpdateSetup();
    rank = HiScoreInsert(GScore);

    // Rows: name, score (7 digits), kills (5), time, level (2)
    y = 128;
    for (i = 0; i < 5; i++) {
        BYTE  num[32];
        BYTE  digits[32];
        BYTE  field[32];
        WORD  start;
        UWORD j;

        strcpy(num, "0000000");
        itoa(HiScores[i].score, digits, 10);
        strcat(num, digits);
        start = strlen(num) - 7;
        if (start < 0) start = 0;
        for (j = 0; j < 7; j++) field[j] = num[start + j];
        field[j] = 0;
        FONTPrint(64, y, HiScores[i].name);
        FONTPrint(176, y, field);

        strcpy(num, "00000");
        itoa(HiScores[i].kills, digits, 10);
        strcat(num, digits);
        start = strlen(num) - 5;
        if (start < 0) start = 0;
        for (j = 0; j < 5; j++) field[j] = num[start + j];
        field[j] = 0;
        FONTPrint(328, y, field);
        FONTPrint(440, y, HiScores[i].time);

        strcpy(num, "00");
        itoa(HiScores[i].level, digits, 10);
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

    ScreenPal = GPalette;
    CopyPal(MenuPal1, GPalette, 0, 0, 256);
    sel = 6;
    PalGroup[sel].Pulse = TRUE;
    wait = 0;
    done = 0;
    while (done == 0) {
        UWORD dir;

        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == 1) done = 9;
        if (fire == TRUE) done = 1;
        if (wait == 0) {
            if (dir == PLAYERUP && sel > 6) {
                SoundPlayQuiet(36);
                PalGroup[sel].Pulse = FALSE;
                PalGroup[sel].Flash = 0x7f;
                sel--;
                PalGroup[sel].Pulse = TRUE;
                PalPhase = 0xff;
                wait = 8;
            }
            if (dir == PLAYERDOWN && sel < 7) {
                SoundPlayQuiet(36);
                PalGroup[sel].Pulse = FALSE;
                PalGroup[sel].Flash = 0x7f;
                sel++;
                PalPhase = 0xff;
                PalGroup[sel].Pulse = TRUE;
                wait = 8;
            }
        } else {
            wait--;
        }
        WaitTimer();
        PalGroupCycle();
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
    BYTE  digits[32];
    DWORD y;
    DWORD i;
    WORD  start;
    BYTE  *name;

    memset(NetLine, ' ', 34);
    NetLine[34] = 0;
    name = NET_Player_Name;
    i = 0;
    while (name[i] != 0) {
        NetLine[i] = name[i];
        i++;
    }
    y = NetSlot * 64 + 96;
    if (name[0] != 0) {
        BYTE  num[32];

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
        FONTPrintNoSpace(64, (UWORD)y, NetLine);
    } else {
        FONTPrint(64, (UWORD)y, NetLine);
    }
    NetSlot++;
    if (NetSlot > 3) NetSlot = 0;
}

// 0x230ac Refresh the next lobby line: 0 is this machine, 1-3 the other
// nodes. One line a frame.
void NetShowNextPlayer(void)
{
    BYTE  digits[32];
    DWORD y;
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
        i = 0;
        while (name[i] != 0) {
            NetLine[i] = name[i];
            i++;
        }
        if (name[0] != 0) {
            BYTE  num[32];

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
        FONTPrintNoSpace(64, (UWORD)y, NetLine);
    } else {
        FONTPrint(64, (UWORD)y, NetLine);
    }
    NetSlot++;
    if (NetSlot > 3) NetSlot = 0;
}

// 0x232d0 Same for the "slots taken" screen: lines 0-3 are nodes 0-3
void NetShowNextSlot(void)
{
    BYTE  digits[32];
    DWORD y;
    DWORD i;
    WORD  start;
    BYTE  *name;

    memset(NetLine, ' ', 34);
    NetLine[34] = 0;
    NetRankPlayers();
    y = NetSlot * 64 + 96;
    if (NETIsPlayer(NetSlot)) {
        name = NETGetPlayerName(NetSlot);
        i = 0;
        while (name[i] != 0) {
            NetLine[i] = name[i];
            i++;
        }
        if (name[0] != 0) {
            BYTE  num[32];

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
        FONTPrintNoSpace(64, (UWORD)y, NetLine);
    } else {
        FONTPrint(64, (UWORD)y, NetLine);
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
    NetSlot = 0;
    ScreenPal = GPalette;
    CopyPal(MenuPal1, GPalette, 0, 0, 256);
    PalGroup[2].Pulse = TRUE;
    NetMessage("ZOOP SLOTS TAKEN");
    for (;;) {
        NET_Update();
        NetShowNextSlot();
        PlayerResponse(&dir, &fire);
        if (KEY[K_ENTER]) fire = TRUE;
        if (KEY[K_ESC] == 1 || fire == TRUE) break;
        WaitTimer();
        PalGroupCycle();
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
    SPRITE *sp;

    if (!NET_Installed) return FALSE;
    NET_Player_Type = NET_NO_PLAYER;
    NET_Player_Score = 0;
    if (!NET_Logged_In) {
        NET_Player_Name[0] = 0;
        NET_Player_Wins = 0;
    }
    NetSlot = 0;
    LoadPalette("gfx\\netplay1.pal", MenuPal1);
    LoadPalette("gfx\\netplay2.pal", MenuPal2);
    LoadPalette("gfx\\netplay3.pal", MenuPal3);
    sp = GSprite;
    for (i = 0; i < 156; i++) {
        sp->active = FALSE;
        sp->update = FALSE;
        sp->id = 0;
        sp->dline = NOLINE;
        sp++;
    }
    PCXImageLoad(&BackPcx, "gfx\\netplay1.imx", buf1);
    Copy2Svga(buf1);
    memcpy(buf2, buf1, 307200);
    MAPUpdateSetup();
    NETClearNames();
    PalGroupInit();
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
    ScreenPal = GPalette;
    CopyPal(MenuPal1, GPalette, 0, 0, 256);
    PalGroup[3].Pulse = TRUE;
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
                PalGroup[2].Pulse = FALSE;
                PalGroup[2].Flash = 0x7f;
                PalPhase = 0xff;
                PalGroup[3].Pulse = TRUE;
                wait = 8;
            }
            if (dir == PLAYERDOWN && sel < 3) {
                SoundPlayQuiet(36);
                sel++;
                PalGroup[3].Pulse = FALSE;
                PalPhase = 0xff;
                PalGroup[3].Flash = 0x7f;
                wait = 8;
                PalGroup[2].Pulse = TRUE;
            }
        } else {
            wait--;
        }
        WaitTimer();
        PalGroupCycle();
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
