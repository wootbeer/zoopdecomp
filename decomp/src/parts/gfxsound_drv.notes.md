gfxsound_drv: 0x10000-0x10d08 and 0x23a13-0x24ccd
==================================================

Functions (0x10000-0x10d08, all decompiled)
-------------------------------------------
OW2 result: "close" = same calls, arguments, loads/stores and conditions; the
differences are OW2 register allocation, branch layout, `imul x,0xc` vs
lea/sub/shl, memory operands, and inlining (see below).

| Addr | Name | Purpose | OW2 |
|---|---|---|---|
| 0x10010 | SvgaStaticInit | C++ static ctor of the global Svga: `VesaFirst = FALSE` (0x10000-0x1000f is `int3; jmp $` and nop padding, not code) | close: original `xor ah,ah; mov [..],ah`, no register saves (static-init routine) |
| 0x1001c | PCXImageDecode | xor 0xaa a buffer in place (.imx -> PCX) | close: 10.0 strength-reduces the index to a pointer |
| 0x10034 | PCXImageLoad | PCXIMAGE::Load(name, buf): header, palette, RLE image | close: 10.0 inlined ReadImage+ReadLine here, OW2 calls ReadImage (OW2 inlines ReadLine into it instead) |
| 0x1026c | PCXImageReadImage | PCXIMAGE::ReadImage: height lines, `buf + width*y` | close (OW2 inlines ReadLine). Never called: only its inlined copy runs |
| 0x1033c | PCXImageReadLine | PCXIMAGE::ReadLine: RLE-decode linebytes bytes | close: branch layout. Never called |
| 0x103ac | GFXSkip | fseek(fp, ftell(fp)+n, SEEK_SET) | close: regs |
| 0x103c4 | GFXFind | scan the file for a 4-char tag | close: branch layout |
| 0x10450 | GFXReadWord | fread(w, 2, 1, fp) | close: regs |
| 0x1046c | GFXReadDword | fread(d, 4, 1, fp) | close: regs |
| 0x10488 | GFXRead | fread(buf, size, 1, fp) | close: regs |
| 0x104a0 | GFXLoad | GFX::Load: whole ZOOP.OUT into OBJList | close: OW2 inlines the GFXRead* helpers (10.0 called them), regs/stack layout |
| 0x10840 | SoundInit | AIL startup, MDI+DIG drivers, wave synth from sfx\zoop.wvl, 16 sequence handles | close: 10.0 peels the first loop iteration, branch layout |
| 0x10968 | SoundLoad | FILE_read an .xmi into SoundTable[SoundCount++] | close: scheduling |
| 0x109cc | SoundPlay | play on the first SEQ_DONE channel of SoundSeq[1..15], volume 120 | close: branch layout, `cmp si,0xf; jb` vs `cmp eax,0xf; jge` |
| 0x10a8c | SoundPlayQuiet | same, volume 38 | close: as SoundPlay |
| 0x10b4c | SoundStop | AIL_stop_sequence(SoundTable[n].seq) (not called) | close |
| 0x10b80 | SoundEnd | AIL_end_sequence(SoundTable[n].seq) (not called) | close |
| 0x10bb4 | SoundResume | AIL_resume_sequence(SoundTable[n].seq) (not called) | close |
| 0x10be8 | MusicPlay | end SoundSeq[0], init with sound n, start | close |
| 0x10c58 | MusicStop | (not called) | close |
| 0x10c7c | MusicEnd | | close |
| 0x10ca0 | MusicResume | (not called) | close |
| 0x10cc4 | SoundFree | AIL_shutdown() | OK |
| 0x10cd0 | SoundVolume | XMIDI and digital master volume (not called) | close |

1 OK, 23 close. Names of the uncalled functions are descriptive.
The .syms gives explicit sizes: the uncalled functions are not found by
tools/funcs.py, so without sizes PCXImageLoad etc. would run into them.

Inlining: the original has PCXIMAGE::ReadImage/ReadLine both as separate
(dead) functions and inlined into Load, but GFX's tiny read helpers NOT
inlined into GFX::Load. OW2 with -oxat (includes -oe) does the opposite in
places. Likely the PCX helpers were inline member functions in pcx.hpp.
Nothing to fix in the C.

Globals
-------
No new globals. zoop.h names used as is. Proposed renames/types:

| Addr | Current | Proposed | Why |
|---|---|---|---|
| OBJECT+0x00 | unk_00 | width | GFXD header word 1, always 32 |
| OBJECT+0x02 | unk_02 | height | GFXD header word 2, always 32 |
| ANIM | p1,p2,p3 | keep (ZOOP.OLD names) | p1 = command, p2 = frame number, p3 unused (see below) |
| 0x48da4 | GFX.palette | keep | object 0's USER palette, 8-bit RGB; never read by the game |

Local #defines added at the top of the .c (not in zoop.h): DIG_HARDWARE_SAMPLE_RATE 1,
DIG_LATENCY 3, DIG_USE_STEREO 7, MDI_SEQUENCES 12 (from ail.h). The prototypes
of the 15 functions above that zoop.h lacks are in the marked block.

Uncertain
---------
- SoundInit's loop counter is DWORD (10.0 strength-reduced it to esi+=4,
  cmp 0x3c); the other loops' counters are UWORD as the code shows.
- PCXImageReadLine: `UWORD c` (stored as a word), run count DWORD (dec ebx;
  cmp ebx,-1), x UDWORD. Matches the code; original types may be int.
- GFXFind return value and the GFXRead* return values are ignored by GFXLoad;
  the helpers are written void.
- The two identical "sfx\\zoop.wvl" literals are two copies in the exe (10.0
  did not merge strings), kept as two literals.

Bugs kept (marked `// BUG:`)
- PCXImageLoad returns FALSE on bad header/palette without fclose.
- GFXFind does not retry the mismatching byte as a tag start (harmless here).
- SoundFree calls AIL_shutdown even when SoundInit failed (not marked; AIL copes).

PORT: spots
-----------
- SvgaStaticInit: static ctor; nothing needed (BSS is zero).
- PCXImageLoad, GFXLoad, SoundInit, SoundLoad: file paths with DOS `\`, uppercase files on disk.
- SoundInit and every Sound*/Music* function: AIL 3.03 (MIDI driver, digital
  driver, wave synthesizer: XMIDI effect notes trigger samples in the .wvl).
  The port replaces AIL; keep the channel logic: music on SoundSeq[0], effects
  on the first of 15 channels whose status is SEQ_DONE, dropped if none.
  Volumes 0-127: effects 120, quiet effects 38, music default.
- AIL_vmm_lock: DPMI page locking, no-op in a port.

Formats as the loader reads them
================================

ZOOP.OUT (GFXLoad 0x104a0)
--------------------------
All little endian. GFXFind leaves the file ONE BYTE PAST the tag (it reads one
more byte after the match), so "skip 7" after a tag = skip the 4-byte size + 3.

Header: "OUT-DATA" (8), UWORD version 6, then the loader reads a DWORD object
count at offset 10 (57 = 0x39 00 00 00; FORMATS.md's "2 bytes + 18 spaces"
is how the file looks, the loader reads 4 bytes). The rest is found by tag
search, not by offsets.

For each object o (OBJD chunk, "OBJD" + DWORD size, not read by the loader):

USER chunk: "USER", DWORD size 0x30c/0x30e, then
  - UWORD object number (1-based, = o+1), 2 bytes (00 01)
  - 768 bytes palette, 8-bit RGB (0-255). Read into GFXCas.palette for o == 0
    only (skip 7 then read 768); other objects skip 0x308. The game never uses it.
  - 8 bytes object name, NUL padded ("BLUECAR", "CARPURPL", ... "NETFONT").
  Object index o is the sprite id (SPRITE.id). The 57 names in order:
  BLUECAR CARPURPL CARGREEN CARORANG PLAYERBL PLAYERPU PLAYERGR PLAYEROR
  BOMBMINE BOMBLINE BOMBCOLO EXPLOSIO BLUEFLAS PURPFLAS GREENFLA ORANGEFL
  REDBOX DUSTCLOU APPEARB B1000 0 1 2 3 4 5 6 7 8 9 100 200 300 400 500 600
  700 800 B S PAUSED LIGHTBEA FONT NUMBERS Z O O2 P KEYFONT TM NETCROSS
  NETSPRIN NETCURLY NETCROSS NETSPRIN NETCURLY NETFONT.

FRAM chunk: "FRAM", DWORD size, DWORD frame count n (loader: skip 3 then read),
then n records of 30 bytes:
  - 14 bytes ignored (editor data: two (x,y)-like word pairs + flags)
  - UWORD image number, 1-based -> FRMList[j] = value - 1
  - 14 bytes ignored
  FRMList = malloc(n*2). It maps a frame number to an index into GData.

GFXD chunk: "GFXD", DWORD size, DWORD (1, ignored) (loader: skip 7), then
  - UWORD width (32) -> OBJECT.unk_00, UWORD height (32) -> unk_02,
    UWORD (1, ignored)
  - DWORD image count m; GData = malloc(m*4)
  - m times: DWORD size, then size bytes of a compiled sprite -> GData[k] = malloc(size)

ANIM chunk: "ANIM" + DWORD size (skipped blind: skip 8), DWORD animation
count a -> OBJECT.numanims (UWORD), ASpeed = malloc(a*2), AData = malloc(a*4). For each:
  - name, NUL terminated, padded to even length (if strlen is even one more
    byte is read), e.g. "CARBD", "CARBDM"
  - UWORD speed -> ASpeed[i] (ticks per step, SPRITE.animtime)
  - DWORD step count s; AData[i] = malloc(s*6)
  - s steps of 3 UWORDs -> ANIM {p1, p2, p3}

Animation steps as the sprite code uses them (SPRITEPrepare 0x11d08, as ZOOP.OLD):
  p1 = command: 5 = kill the sprite; anything else = show image
  GData[FRMList[p2 - 1]] (p2 = 1-based frame number) and advance; then if the
  NEXT step's p1 is 1 (loop) or 2 (stop) the position resets to 0, and on 2
  animation stops (animtog = FALSE). p3 is never read (values 0/254/255 seen).
  E.g. CARBD: (0,1,254) (2,254,254) = show frame 1, stop.

Compiled sprite (GData[k], drawn by BlitComp8Sprite32x32 0x1d36c)
---------------------------------------------------------------
32x32 only, transparent colour 0 implicit:
  - 64 bytes: 32 UWORD offsets of each line's data, relative to byte 64
    (the blitter ignores them, it walks the data sequentially).
  - per line (32 lines), 4 groups of 8 pixels: one mask byte, then one pixel
    byte for every set bit. Bit 7 = leftmost pixel of the group (x+0), bit 0 =
    x+7; pixel bytes in left-to-right order. Unset bits leave the destination
    alone (BlitComp8SSprite32x32 0x1d948 clears the 8 destination bytes to 0
    first). Destination pitch 640 (buf1/buf2 layout).
  Checked: size = 64 + sum(1 + popcount(mask)) and the offset table agree for
  every image in ZOOP.OUT.
  Decode: for y in 0..31, for g in 0..3: m = *p++; for b in 0..7: if m & (0x80>>b): dst[y*640 + g*8 + b] = *p++.

.IMX / .PCX (PCXImageLoad 0x10034)
-----------------------------------
.IMX = PCX with every byte xor 0xaa. Load:
  1. read the 128-byte header, xor 0xaa; require manufacturer 10, version 5.
  2. bits = (bitsperpixel == 1) ? nplanes : bitsperpixel; require 8.
  3. fseek(-769, SEEK_END); the raw byte must be 0xa6 (= 12 ^ 0xaa); read 768
     palette bytes, xor 0xaa, each >> 2 -> PCXIMAGE.palette as VGA DAC values
     0-63. That is where the palette goes; callers pass it to SPal/GMorphPal
     (e.g. BackPcx.palette). Loading does NOT set the DAC.
  4. fseek(128); linebytes = bytesperline, width = xmax-xmin+1, height = ymax-ymin+1.
  5. for each line y: standard PCX RLE (byte ^ 0xaa; if top two bits set, count
     = low 6 bits and the next byte ^ 0xaa is repeated count times; else a
     literal) until linebytes bytes, written at buf + width*y. Lines are packed
     at `width` but each writes `linebytes` bytes (equal for the 640-wide game
     images; with an odd width the pad byte would spill into the next line and be
     overwritten). buf must hold width*height (+ linebytes-width) bytes.
  Image data is single plane, 8 bit; no clipping of the RLE run against
  linebytes (a run crossing the line end writes past it, as in the original).

ZOOP.WVL (SoundInit)
--------------------
FILE_read("sfx\\zoop.wvl", NULL) loads the whole file (AIL allocates), locked,
then AIL_create_wave_synthesizer(SoundDig, SoundMdi, wvl, 16). The wave
synthesizer handle is discarded. AIL preferences set before the drivers:
MDI_SEQUENCES 16, then DIG_LATENCY 30, DIG_USE_STEREO 1, DIG_HARDWARE_SAMPLE_RATE 22050.

Second range 0x23a13-0x24ccd: libraries, not decompiled
=======================================================
FORMATS.md's layout row "0x23a13-0x24ccd SVGA and UniVBE library" is wrong:
there is no game, SVGA, UniVBE, keyboard or mouse code here (those are at
0x2ac9b-0x2bfc8+ per syms.txt). This range is:

AIL 3.03 DOS support module (Miles; names from the AIL 3 DOS API as I recall it, the
FILE_*/MEM_* names already in syms.txt kept; DLL_* names are a guess):
| Addr | Name | What |
|---|---|---|
| 0x23a13 | (data) | 2 DWORDs 0x2020 in the code object, default flags of DLL_size/DLL_load |
| 0x23a1b | DLL_read_block | descriptive: read len bytes at offset from a file (lseek+read) or a memory image (flag 1: memcpy); returns offset+len |
| 0x23a62 | AIL_mem_use_malloc | set the allocator pointer [0x42eb4], return old |
| 0x23a72 | AIL_mem_use_free | set the free pointer [0x42eb8], return old |
| 0x23a82 | MEM_alloc_lock (AIL_mem_alloc_lock) | allocate via [0x42eb4] and vmm-lock |
| 0x23aa3 | MEM_free_lock (AIL_mem_free_lock) | unlock and free via [0x42eb8] |
| 0x23ac4 | AIL_mem_alloc_DOS | DPMI 0x100 allocate DOS memory (paras, &linear, &realptr, &selector), locks it |
| 0x23b49 | AIL_mem_free_DOS | DPMI 0x101 |
| 0x23b75 | AIL_vmm_lock_range | DPMI 0x600 lock linear range |
| 0x23bde | AIL_vmm_unlock_range | DPMI 0x601 |
| 0x23c03 | AIL_vmm_lock | lock (p, size) |
| 0x23c1a | AIL_vmm_unlock | |
| 0x23c31 | DLL_size | size of an LE/LX driver image ("LX" at 0x407b8); not reached from game code |
| 0x23d60 | DLL_load | load and relocate a driver image |
| 0x241e8 | FILE_error | return last FILE_* error [0x42eb0] |
| 0x241ee | FILE_size | open/filelength/close |
| 0x2423a | FILE_read | read a whole file, allocating (locked) if dest is NULL |
| 0x242d7 | FILE_write | |
| 0x2433c | FILE_append | |

Watcom C run-time stdio (10.0 library modules):
0x243a9 __open_flags, 0x2445d __doopen, 0x24525 _fsopen, 0x24540 fopen,
0x2454a (freopen's close helper), 0x245b2 freopen, 0x245d6 fread,
0x247a0 __update_buffer, 0x247e2 fseek, 0x248de fgetc, 0x24967 __filbuf,
0x24996 __fill_buffer, 0x24a41 fclose, 0x24a70 __shutdown_stream,
0x24a85 hex digit helper and 0x24a91 __MkTmpFile ("t....._..tmp"),
0x24afa __doclose, 0x24b83 ftell, 0x24bb4 malloc (a jmp to 0x2d464).

AIL 3.03 core starts at 0x24bb9: 0x24bb9 locks the AIL code 0x24bb9-0x29eee
and its data once (descriptive name AIL_core_vmm_lock); 0x24c61 advances the
hh:mm:ss.cc counters at 0x13d264-0x13d278 used by the AIL debug log
timestamp "[%.02u:%.02u:%.02u.%.02u]" (descriptive AIL_debug_timestamp_tick,
called through a pointer). AIL_debug_log follows at 0x24ccd.
All of these are in gfxsound_drv.syms for naming only.
