#include "zoop.h"

/*
 * Portable C version of the gfxcomp8 sprite blitter (gfxcomp8.asm,
 * 0x1b988-0x1e5b0 in GLOAD.EXE). The port uses this instead of the asm.
 *
 * A compressed 32x32 image is 32 UWORD row offsets (not needed to draw the
 * whole sprite) followed by 32 rows of 4 groups; each group is a mask byte,
 * bit 7 = leftmost of its 8 pixels, 1 = opaque, then one colour byte per set
 * bit, left to right. Details in gfxcomp8.notes.md.
 */

#define COMP8_SIZE      32          // sprites are always 32x32
#define COMP8_GROUPS    (COMP8_SIZE / 8)
#define COMP8_HEADER    (COMP8_SIZE * 2)    // UWORD row offsets, skipped
#define COMP8_STRIDE    640         // width of buf1/buf2 (Yoffset[] steps)

// One 8 pixel group: the asm's run handler for this mask (RunTable, 0x1cf6c).
// Returns the source pointer past the group's colour bytes.
static UBYTE *DrawComp8Group(UBYTE mask, UBYTE *src, UBYTE *dest)
{
    UBYTE bit;

    // Three of the hand-written handlers copy the wrong bytes. No frame in
    // ZOOP.OUT uses these masks, but keep them as the original drew them.
    switch (mask) {
    case 0x62:  // .##...#.
        // BUG: pixel 6 gets colour byte 1 again instead of byte 2
        dest[1] = src[0];
        dest[2] = src[1];
        dest[6] = src[1];
        return src + 3;
    case 0x65:  // .##..#.#
        // BUG: second word read from src+1, not src+2: byte 3 is never drawn
        dest[1] = src[0];
        dest[2] = src[1];
        dest[5] = src[1];
        dest[7] = src[2];
        return src + 4;
    case 0x6e:  // .##.###.
        // BUG: pixel 4 is read back from dest[2] (just written) instead of src[2]
        dest[1] = src[0];
        dest[2] = src[1];
        dest[4] = dest[2];
        dest[5] = src[3];
        dest[6] = src[4];
        return src + 5;
    }

    for (bit = 0x80; bit != 0; bit >>= 1, dest++) {
        if (mask & bit) {
            *dest = *src++;
        }
    }
    return src;
}

// 0x1d36c draws a sprite with transparency at dest (a pixel of a 640 wide buffer)
void BlitComp8Sprite32x32(UBYTE *image, UBYTE *dest)
{
    UBYTE *src;
    int row, group;

    src = image + COMP8_HEADER;
    for (row = 0; row < COMP8_SIZE; row++) {
        for (group = 0; group < COMP8_GROUPS; group++) {
            UBYTE mask = *src++;
            src = DrawComp8Group(mask, src, dest + group * 8);
        }
        dest += COMP8_STRIDE;
    }
}

// 0x1d948 same, but every group is cleared to colour 0 first, so the whole
// 32x32 square is replaced (transparent pixels become 0)
void BlitComp8SSprite32x32(UBYTE *image, UBYTE *dest)
{
    UBYTE *src;
    int row, group;

    src = image + COMP8_HEADER;
    for (row = 0; row < COMP8_SIZE; row++) {
        for (group = 0; group < COMP8_GROUPS; group++) {
            UBYTE mask = *src++;
            memset(dest + group * 8, 0, 8);
            src = DrawComp8Group(mask, src, dest + group * 8);
        }
        dest += COMP8_STRIDE;
    }
}
