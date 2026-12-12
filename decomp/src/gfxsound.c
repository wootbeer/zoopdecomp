#include "zoop.h"

/*
 * pcx.cpp, gfx (ZOOP.OUT loader) and sound.cpp: code 0x10000-0x10d08.
 * The C++ methods take the object first (Watcom passes `this` in EAX).
 * The libraries in 0x23a13-0x24ccd (AIL DOS helpers, Watcom stdio) are not
 * decompiled: see notes/gfxsound.md.
 */

// sound.cpp data (BSS 0x44138-0x4448b), in address order
HMDIDRIVER SoundMdi;                    // 0x44138
HDIGDRIVER SoundDig;                    // 0x4413c
UWORD SoundCount;                       // 0x44140
SOUNDENTRY SoundTable[64];              // 0x44144
HSEQUENCE SoundSeq[16];                 // 0x44444
BOOL SoundInstalled;                    // 0x44488
BOOL SoundFx;                           // 0x44489
BOOL SoundMusic;                        // 0x4448a

//===========================================================================
// Svga static constructor
//===========================================================================

// 0x10010 SVGA::SVGA() for the global Svga, run by the C++ static init
// (it is the first thing in the code object). It does not save EAX.
// PORT: BSS is zeroed anyway; nothing to do before main.
void SvgaStaticInit(void)
{
    Svga.VesaFirst = FALSE;
}


//===========================================================================
// PCXIMAGE (pcx.cpp). The game only loads .imx files: PCX xor 0xaa.
//===========================================================================

// 0x1001c Undo the .imx xor in place
void PCXImageDecode(PCXIMAGE *p, UBYTE *buf, UDWORD len)
{
    UDWORD i;

    for (i = 0; i < len; i++) buf[i] = buf[i] ^ 0xaa;
}



// 0x10034 PCXIMAGE::Load: read a 256 colour .imx into buf (width x height,
// no padding) and its palette, scaled to 0-63, into p->palette
BOOL PCXImageLoad(PCXIMAGE *p, char *name, UBYTE *buf)
{
    FILE *fp;
    UWORD i;

    // PORT: file path (DOS backslashes, case-insensitive file system)
    fp = fopen(name, "rb");
    if (fp == NULL) return FALSE;

    // BUG: the early returns below leave fp open
    if (fread(&p->header, 1, sizeof(PCXHEADER), fp) != sizeof(PCXHEADER)) return FALSE;
    PCXImageDecode(p, (UBYTE *)&p->header, sizeof(PCXHEADER));

    if (p->header.manufacturer != 10 || p->header.version != 5) return FALSE;

    if (p->header.bitsperpixel == 1) p->bits = p->header.nplanes;
    else p->bits = p->header.bitsperpixel;
    if (p->bits != 8) return FALSE;

    // 256 colour palette: a 12 marker byte then 768 bytes at the end of the file
    if (fseek(fp, -769, SEEK_END) != 0 || fgetc(fp) != (12 ^ 0xaa)
     || fread(p->palette, 1, 768, fp) != 768) return FALSE;
    PCXImageDecode(p, p->palette, 768);
    for (i = 0; i < 768; i++) p->palette[i] = p->palette[i] >> 2;

    fseek(fp, 128, SEEK_SET);
    p->linebytes = p->header.bytesperline;
    p->width = p->header.xmax - p->header.xmin + 1;
    p->height = p->header.ymax - p->header.ymin + 1;
    PCXImageReadImage(p, buf, fp);

    fclose(fp);
    return TRUE;
}

// 0x1026c PCXIMAGE::ReadImage. Expanded in Load; this copy is never called.
// The original has ReadLine expanded here. 10.0a with -oxat does not expand
// non-inline functions (pcx.cpp may have been built with -oe=N, which gives
// exactly this code), so the expansion is written out by hand: ifp, lp and
// lfp stand for the copies of the arguments that the expansion makes, and
// give the stack slots the original has.
void PCXImageReadImage(PCXIMAGE *p, UBYTE *buf, FILE *fp)
{
    FILE *ifp = fp;
    UWORD y;

    for (y = 0; y < p->height; y++) {
        // PCXImageReadLine(p, buf + y * p->width, fp)
        UBYTE *dest = buf + y * p->width;
        PCXIMAGE *lp = p;
        FILE *lfp = ifp;
        UWORD c;
        UDWORD x;
        DWORD count;

        x = 0;
        do {
            c = fgetc(lfp) ^ 0xaa;
            if ((UWORD)(c & 0xc0) == (UWORD)0xc0) {
                count = c & 0x3f;
                c = fgetc(lfp) ^ 0xaa;
                while (count--) dest[x++] = c;
            }
            else dest[x++] = c;
        } while (x < lp->linebytes);
    }
}

// 0x1033c PCXIMAGE::ReadLine: RLE decode one line of linebytes bytes.
// Expanded in ReadImage and Load; this copy is never called.
void PCXImageReadLine(PCXIMAGE *p, UBYTE *dest, FILE *fp)
{
    UDWORD x;
    UWORD c;
    DWORD count;

    x = 0;
    do {
        c = fgetc(fp) ^ 0xaa;
        if ((UWORD)(c & 0xc0) == (UWORD)0xc0) {
            count = c & 0x3f;
            c = fgetc(fp) ^ 0xaa;
            while (count--) dest[x++] = c;
        }
        else dest[x++] = c;
    } while (x < p->linebytes);
}

//===========================================================================
// GFX: gfx\zoop.out (format in notes/gfxsound.md)
//===========================================================================

// 0x103ac Skip n bytes
void GFXSkip(GFX *g, DWORD n)
{
    fseek(g->fp, ftell(g->fp) + n, SEEK_SET);
}

// 0x103c4 Read on until the chunk tag has been passed. The file is left one
// byte AFTER the tag, which is why the skips after it are odd numbers.
// BUG: after a partial match the byte that broke it is not tried as the
// first byte of the tag again (harmless for the tags in zoop.out)
BOOL GFXFind(GFX *g, char *tag)
{
    UWORD len, match;
    UBYTE c;

    len = strlen(tag);
    match = 0;
    fread(&c, 1, 1, g->fp);
    while (match != len && !feof(g->fp)) {
        if (c == tag[match]) match++;
        else match = 0;
        fread(&c, 1, 1, g->fp);
    }
    return match == len;
}

// 0x10450
void GFXReadWord(GFX *g, UWORD *w)
{
    fread(w, 2, 1, g->fp);
}

// 0x1046c
void GFXReadDword(GFX *g, DWORD *d)
{
    fread(d, 4, 1, g->fp);
}

// 0x10488
void GFXRead(GFX *g, void *buf, DWORD size)
{
    fread(buf, size, 1, g->fp);
}

// 0x104a0 GFX::Load: read every object of a ZOOP.OUT file into g->OBJList.
// Nothing is checked after the fopen; the tag searches' results are ignored.
BOOL GFXLoad(GFX *g, char *name)
{
    // The nested blocks below only place the declarations: with them
    // WATCOM 10.0 gives the locals the stack slots the original has
    // (slots follow the order the compiler first meets the variables).
    DWORD numobjs;
    UWORD frame;

    // PORT: file path
    g->fp = fopen(name, "rb");
    if (g->fp == NULL) return FALSE;

    GFXSkip(g, 10);                             // "OUT-DATA", version
    {
    UWORD o, width;

    GFXReadDword(g, &numobjs);
    g->OBJList = (OBJECT *)malloc(numobjs * sizeof(OBJECT));

    for (o = 0; o < numobjs; o++) {
        // Only the first object's palette is kept (and nothing uses it)
        GFXFind(g, "USER");
        if (o == 0) {
            GFXSkip(g, 7);
            GFXRead(g, g->palette, 768);
        }
        else GFXSkip(g, 0x308);

        // Frame list: frame number (1-based) -> image index
        GFXFind(g, "FRAM");
        GFXSkip(g, 3);
        {
        DWORD numframes;
        UWORD height;

        GFXReadDword(g, &numframes);
        g->OBJList[o].FRMList = (UWORD *)malloc(numframes * sizeof(UWORD));
        {
        UWORD i;

        for (i = 0; i < numframes; i++) {
            GFXSkip(g, 14);
            GFXReadWord(g, &frame);
            g->OBJList[o].FRMList[i] = frame - 1;
            GFXSkip(g, 14);
        }

        // Images in the compiled sprite format
        {
        DWORD numgfx;

        GFXFind(g, "GFXD");
        GFXSkip(g, 7);
        {
        DWORD numanims;

        GFXReadWord(g, &width);
        {
        DWORD numsteps;
        UWORD p2;

        GFXReadWord(g, &height);
        GFXReadWord(g, &frame);                 // not used
        g->OBJList[o].unk_00 = width;
        g->OBJList[o].unk_02 = height;
        GFXReadDword(g, &numgfx);
        g->OBJList[o].GData = (UBYTE **)malloc(numgfx * sizeof(UBYTE *));
        for (i = 0; i < numgfx; i++) {
            DWORD size;

            GFXReadDword(g, &size);
            g->OBJList[o].GData[i] = (UBYTE *)malloc(size);
            GFXRead(g, g->OBJList[o].GData[i], size);
        }

        // Animations ("ANIM" tag and size skipped blind)
        GFXSkip(g, 8);
        GFXReadDword(g, &numanims);
        g->OBJList[o].numanims = numanims;
        g->OBJList[o].ASpeed = (UWORD *)malloc(numanims * sizeof(UWORD));
        g->OBJList[o].AData = (ANIM **)malloc(numanims * sizeof(ANIM *));
        {
        UWORD a;

        for (a = 0; a < numanims; a++) {
            DWORD len;

            // Name, NUL terminated, padded to an even length
            len = 0;
            while ((UBYTE)fgetc(g->fp) != 0) len++;
            if ((len & 1) == 0) fgetc(g->fp);

            GFXReadWord(g, &g->OBJList[o].ASpeed[a]);
            {
            UWORD p1;

            GFXReadDword(g, &numsteps);
            g->OBJList[o].AData[a] = (ANIM *)malloc(numsteps * sizeof(ANIM));
            {
            UWORD s, p3;

            for (s = 0; s < numsteps; s++) {
                GFXReadWord(g, &p1);
                GFXReadWord(g, &p2);
                GFXReadWord(g, &p3);
                g->OBJList[o].AData[a][s].p1 = p1;
                g->OBJList[o].AData[a][s].p2 = p2;
                g->OBJList[o].AData[a][s].p3 = p3;
            }
            }
            }
        }
        }
        }
        }
        }
        }
        }
    }
    }

    fclose(g->fp);
    return TRUE;
}


//===========================================================================
// Sound (sound.cpp). Music and effects are XMIDI sequences; the effects'
// notes play samples from sfx\zoop.wvl through AIL's wave synthesizer.
// SoundSeq[0] plays music, SoundSeq[1..15] effects.
//===========================================================================

// 0x10840
void SoundInit(void)
{
    void *wavelib;
    DWORD i;

    SoundInstalled = TRUE;
    // PORT: AIL 3.03 (DOS sound drivers, MDI.INI/DIG.INI from SETSOUND)
    AIL_startup();
    AIL_set_preference(MDI_SEQUENCES, 16);
    AIL_install_MDI_INI(&SoundMdi);
    if (SoundMdi == NULL) {
        SoundInstalled = FALSE;
        return;
    }
    AIL_set_preference(DIG_LATENCY, 30);
    AIL_set_preference(DIG_USE_STEREO, 1);
    AIL_set_preference(DIG_HARDWARE_SAMPLE_RATE, 22050);
    AIL_install_DIG_INI(&SoundDig);
    if (SoundDig == NULL) {
        SoundInstalled = FALSE;
        return;
    }
    // PORT: file path
    wavelib = FILE_read("sfx\\zoop.wvl", NULL);
    if (wavelib == NULL) {
        SoundInstalled = FALSE;
        return;
    }
    AIL_vmm_lock(wavelib, FILE_size("sfx\\zoop.wvl"));
    AIL_create_wave_synthesizer(SoundDig, SoundMdi, wavelib, 16);
    SoundSeq[0] = AIL_allocate_sequence_handle(SoundMdi);       // music
    for (i = 0; i < 15; i++) SoundSeq[i + 1] = AIL_allocate_sequence_handle(SoundMdi);   // effects
    SoundCount = 0;
}

// 0x10968 Load the next sound (an .xmi file) into SoundTable
void SoundLoad(char *name, DWORD seqnum)
{
    SOUNDENTRY *se;

    se = &SoundTable[SoundCount];
    // PORT: file path
    se->data = FILE_read(name, NULL);
    AIL_vmm_lock(se->data, FILE_size(name));
    se->seqnum = seqnum;
    SoundCount++;
}

// 0x109cc Play sound n on the first idle effect channel; dropped if none
void SoundPlay(UWORD n)
{
    SOUNDENTRY *se;
    BOOL found;

    if (SoundInstalled != FALSE && SoundFx != FALSE) {
        se = &SoundTable[n];
        found = FALSE;
        for (n = 0; n < 15; n++) {          // n reused as the channel counter
            if (AIL_sequence_status(SoundSeq[n + 1]) == SEQ_DONE) {
                found = TRUE;
                se->seq = SoundSeq[n + 1];
                break;
            }
        }
        if (found) {
            AIL_init_sequence(se->seq, se->data, se->seqnum);
            AIL_set_sequence_volume(se->seq, 120, 0);
            AIL_start_sequence(se->seq);
        }
    }
}

// 0x10a8c SoundPlay at volume 38
void SoundPlayQuiet(UWORD n)
{
    SOUNDENTRY *se;
    BOOL found;

    if (SoundInstalled != FALSE && SoundFx != FALSE) {
        se = &SoundTable[n];
        found = FALSE;
        for (n = 0; n < 15; n++) {          // n reused as the channel counter
            if (AIL_sequence_status(SoundSeq[n + 1]) == SEQ_DONE) {
                found = TRUE;
                se->seq = SoundSeq[n + 1];
                break;
            }
        }
        if (found) {
            AIL_init_sequence(se->seq, se->data, se->seqnum);
            AIL_set_sequence_volume(se->seq, 38, 0);
            AIL_start_sequence(se->seq);
        }
    }
}

// 0x10b4c (not called)
void SoundStop(UWORD n)
{
    SOUNDENTRY *se;

    if (SoundInstalled == FALSE) return;
    se = &SoundTable[n];
    AIL_stop_sequence(se->seq);
}

// 0x10b80 (not called)
void SoundEnd(UWORD n)
{
    SOUNDENTRY *se;

    if (SoundInstalled == FALSE) return;
    se = &SoundTable[n];
    AIL_end_sequence(se->seq);
}

// 0x10bb4 (not called)
void SoundResume(UWORD n)
{
    SOUNDENTRY *se;

    if (SoundInstalled == FALSE) return;
    se = &SoundTable[n];
    AIL_resume_sequence(se->seq);
}

// 0x10be8 Restart the music channel with sound n
void MusicPlay(UWORD n)
{
    SOUNDENTRY *se;

    if (SoundInstalled == FALSE || SoundMusic == FALSE) return;
    se = &SoundTable[n];
    AIL_end_sequence(SoundSeq[0]);
    AIL_init_sequence(SoundSeq[0], se->data, se->seqnum);
    AIL_start_sequence(SoundSeq[0]);
}

// 0x10c58 (not called)
void MusicStop(void)
{
    if (SoundInstalled == FALSE) return;
    AIL_stop_sequence(SoundSeq[0]);
}

// 0x10c7c
void MusicEnd(void)
{
    if (SoundInstalled == FALSE) return;
    AIL_end_sequence(SoundSeq[0]);
}

// 0x10ca0 (not called)
void MusicResume(void)
{
    if (SoundInstalled == FALSE) return;
    AIL_resume_sequence(SoundSeq[0]);
}

// 0x10cc4 Called even when SoundInit failed
void SoundFree(void)
{
    AIL_shutdown();
}

// 0x10cd0 (not called)
void SoundVolume(DWORD music, DWORD digital)
{
    if (SoundInstalled == FALSE) return;
    AIL_set_XMIDI_master_volume(SoundMdi, music);
    AIL_set_digital_master_volume(SoundDig, digital);
}
