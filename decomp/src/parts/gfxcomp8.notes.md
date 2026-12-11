# gfxcomp8 (0x1b988-0x1e5b0)

Hand-written assembly (TASM in the original): a transparent sprite blitter for
32x32 "compressed 8 bit" images, drawn into the 640 byte wide off-screen
buffers (`buf1`/`buf2` + `Yoffset[y] + x`).

Files:
- `gfxcomp8.asm`: the source. Assembles with Open Watcom wasm to the original bytes at 0x1b988-0x1e5a4 (all 11292 bytes identical, the 512 relocations at the same places and pointing at the same targets).
- `gen_gfxcomp8.py`: writes `gfxcomp8.asm`. The handlers follow no rule (see below), so it takes their instruction lists from GLOAD.EXE once with capstone and prints them as source with labels and comments; the table and the two routines are written out in the script. The `.asm` is the source; the script is only for recreating it.
- `gfxcomp8.c`: portable C with the same two entry points and the same results, bugs included, for the port.
- `gfxcomp8.syms`: the 256 handlers (`Run_<mask in binary>`), `RunTable`, and the two routines.

## Functions

| Address | Name | Purpose | OW2 match |
|---|---|---|---|
| 0x1b988-0x1cf6b | `Run_00000000` ... `Run_11111111` | 256 run handlers, one per 8 pixel mask | asm: byte-identical (wasm) |
| 0x1cf6c | `RunTable` | 256 dwords, handler for each mask byte (data in the code object) | asm: identical |
| 0x1d36c | `BlitComp8Sprite32x32` | draw a sprite, transparent pixels leave the buffer alone | asm: identical. C: different code by design (the asm is fully unrolled), same output |
| 0x1d948 | `BlitComp8SSprite32x32` | "solid" version: transparent pixels become colour 0 | as above |
| 0x1e5a4-0x1e5af | (padding) | 12 zero bytes: linker alignment before the next module at 0x1e5b0, not in the source | |

`build.sh` on `gfxcomp8.c` reports DIFF for both routines, as expected: the C is a loop, the original is 128 unrolled calls through a jump table. The C was checked against the original code by emulation instead (below).

## Image format (compressed 32x32, `SPRITE.image`, frames in ZOOP.OUT)

| Offset | Size | |
|---|---|---|
| 0 | 32 x UWORD | offset of each row's data, counted from offset 64. Row 0 is 0. The blitters skip it (`add esi, 64`); it would let a clipping blitter start at any row. Nothing in this module reads it. |
| 64 | ... | 32 rows, each 4 groups of 8 pixels, left to right |

Group: one mask byte, then one colour byte per set bit of the mask. Bit 7 is the leftmost pixel of the group, bit 0 the rightmost; 1 = opaque (copy the next colour byte), 0 = transparent (no byte stored). Colour bytes are in the order of the pixels, left to right. A row is therefore 4 to 36 bytes, a whole image 192 (all transparent) to 1216 bytes (all opaque). There is no end marker and no size field; colour 0 is an ordinary opaque colour.

Checked on all 934 frames in ZOOP.OUT: the row offsets match the data, and each frame ends exactly where its 32nd row does.

ZOOP.OUT, as far as needed to find the frames (from GFXLoad 0x104a0): after the `GFXD` tag the loader's tag search has already read one more byte; it then skips 7, reads UWORD width (32), UWORD height (32), UWORD (1), DWORD frame count, then per frame a DWORD size and that many bytes of image (each malloc'd). In file terms: frame data starts at `index("GFXD") + 4 + 1 + 7 + 6 + 4`.

## Entry points and handlers

Both routines: Watcom register calling, `eax` = image, `edx` = destination (top-left pixel in a 640 byte wide buffer). They push and pop eax, ebx, ecx, esi, edi, so every register comes back unchanged (edx and ebp are never touched; flags are not preserved). `ebx` is zeroed once and only `bl` changes, so `call RunTable[ebx*4]` indexes the table by the mask byte.

Per row: 4 times `mov bl,[esi] / inc esi / call RunTable[ebx*4]`, then `add edi, 640-32`. Fully unrolled, 32 rows, no loop.

`BlitComp8SSprite32x32` additionally does `mov dword ptr [edi],0 / mov dword ptr [edi+4],0` before each call, so the 8 pixels are cleared to 0 and then the opaque ones drawn. ZOOP.OLD uses it for sprites that have to erase what was under them (drawn into both buffers).

Run handler for mask M: in esi = the group's colour bytes, edi = its 8 destination pixels. Copies the opaque pixels with byte/word/dword moves through al/ah/ax/eax, then `add esi, popcount(M)` (or `inc esi`), `add edi, 8`, `ret`. Clobbers eax only. Mask 0 is just `add edi,8 / ret`.

The handlers were written by hand: whether two separate pixels share one word load, al or ah, how a run of 3 is split, follow no consistent rule. That is why the generator copies them instead of computing them.

Each forward `jmp` at the start of the two routines is `EB 03 90 90 90`: one-pass TASM reserved 5 bytes for a forward jump, found it short, and padded with nops. The source writes that out (`jmp short` + 3 `nop`).

### Bugs in three handlers (kept in both the asm and the C)

Found by tracing every handler symbolically and comparing with "copy colour byte k to the k-th set pixel":

| Mask | Pixels | What it does | Should be |
|---|---|---|---|
| 0x62 `.##...#.` | 1,2,6 | pixel 6 = byte 1 (`mov al,[esi+1]`) | byte 2 |
| 0x65 `.##..#.#` | 1,2,5,7 | second word read from `[esi+1]`: pixel 5 = byte 1, pixel 7 = byte 2; byte 3 never drawn | bytes 2, 3 |
| 0x6e `.##.###.` | 1,2,4,5,6 | pixel 4 read from `[edi+2]`, the destination, which was just written with byte 1 | byte 2 |

esi still advances by the right amount in all three, so the rest of the sprite is not affected. No frame in ZOOP.OUT uses any of these three masks, so they never show in the game. All other 253 handlers are exact.

## C version

`DrawComp8Group` (static) does one group: the three buggy masks explicitly, otherwise a bit loop from bit 7 down. The two public functions loop 32 rows x 4 groups, stride 640; the S version `memset`s the group to 0 first. No hardware access: nothing to hook for the port except that the destination buffer must be 640 bytes wide (`COMP8_STRIDE`), as buf1/buf2 are. There is no clipping, in the original either: callers must keep the 32x32 square inside the buffer.

## Checking

Bytes of the asm (scripts in the scratchpad, not part of the outputs):

    python3 src/parts/gen_gfxcomp8.py > src/parts/gfxcomp8.asm
    /opt/ow/binl64/wasm -q -fo=g8.o src/parts/gfxcomp8.asm
    # compare OMF _TEXT with GLOAD.EXE 0x1b988-0x1e5a4, masking relocations (tools/le.py, tools/omf.py)

Result: 11292/11292 bytes identical, relocation sets equal, relocated targets equal.

C against the original: the original code bytes (with LE fixups applied) were run under unicorn and compared with `gfxcomp8.c` built as a shared library, on random 640 wide destination buffers at random x: all 934 ZOOP.OUT frames, 300 random images and 50 images made of the three buggy masks, both entry points: 2568 runs, all identical. The emulation also confirmed that both routines return with every register as it was. A copy of the C with one bug case removed fails the test, so it does catch differences. Sheets of frames drawn by the C version: `/tmp/claude-0/s/286681796227/scratchpad/sprites/*.png` (LEVPLAY1.PAL).

## Globals / names

- `RunTable` 0x1cf6c (code object): `void (*RunTable[256])()`, the handler table. Only this module uses it.
- Public names in the asm: `BlitComp8Sprite32x32_`, `BlitComp8SSprite32x32_` (Watcom register-call decoration of the `extern "C"` prototypes in zoop.h/ZOOP.OLD).

## PORT

- Use `gfxcomp8.c` instead of `gfxcomp8.asm`. It assumes a 640 byte buffer stride, like the original.
