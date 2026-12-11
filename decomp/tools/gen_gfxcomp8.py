"""Write gfxcomp8.asm, the source of the gfxcomp8 sprite blitter (0x1b988-0x1e5b0).

usage: python3 gen_gfxcomp8.py [GLOAD.EXE] > gfxcomp8.asm

The 256 run handlers were written by hand: which pixels share a load, al or ah,
byte/word/dword splits and three outright bugs follow no rule, so they cannot be
regenerated from a formula without losing the byte match.  This script therefore
lifts their instruction lists from the exe once (with capstone) and prints them
as plain assembly, with a label and pixel picture per handler; the rest of the
file (table, the two blit routines) is written out here.  gfxcomp8.asm is the
source; rerun this only to recreate it.

Check: wasm -fo=g8.o gfxcomp8.asm, then compare with the exe (see
notes/gfxcomp8.md, "Checking the bytes").
"""
import os, struct, sys

import capstone
from capstone.x86 import X86_OP_REG, X86_OP_MEM, X86_OP_IMM

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(here, '..', '..', 'tools'))
from le import LE

START, TABLE, BLIT, SBLIT, END = 0x1b988, 0x1cf6c, 0x1d36c, 0x1d948, 0x1e5a4

# handlers known to copy the wrong source byte (see notes); flagged in the output
BUGS = {
    0x62: 'BUG: pixel 6 gets source byte 1 again instead of byte 2',
    0x65: 'BUG: reads the second word from [esi+1], not [esi+2]: pixel 5 = byte 1, pixel 7 = byte 2 (byte 3 is skipped)',
    0x6e: 'BUG: loads pixel 4 from [edi+2] (the destination, just written with byte 1) instead of [esi+2]',
}


def operand(ins, op):
    if op.type == X86_OP_REG:
        return ins.reg_name(op.reg)
    if op.type == X86_OP_IMM:
        return str(op.imm)
    base = ins.reg_name(op.mem.base)
    return '[%s+%d]' % (base, op.mem.disp) if op.mem.disp else '[%s]' % base


def handler_lines(md, code, addr):
    out = []
    for ins in md.disasm(code, addr):
        ops = ', '.join(operand(ins, o) for o in ins.operands)
        out.append('\t\t%s\t%s' % (ins.mnemonic, ops) if ops else '\t\t' + ins.mnemonic)
    return out


def main():
    exe = sys.argv[1] if len(sys.argv) > 1 else os.environ.get('ZOOP_EXE', os.path.join(here, '..', 'GLOAD.EXE'))
    le = LE(exe)
    obj = le.objects[0]
    mem = bytes(obj['data'])
    get = lambda a, n: mem[a - obj['base']:a - obj['base'] + n]
    # table entries are object offsets (the code object is at 0x10000)
    starts = [struct.unpack_from('<I', get(TABLE + 4 * i, 4))[0] + obj['base'] for i in range(256)] + [TABLE]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    p = print
    p(HEADER)
    for m in range(256):
        pic = ''.join('#' if m >> (7 - i) & 1 else '.' for i in range(8))
        p('Run_%s:\t\t\t\t; %s  %d pixel%s' % (format(m, '08b'), pic, bin(m).count('1'),
                                              '' if bin(m).count('1') == 1 else 's'))
        if m in BUGS:
            p('\t\t; ' + BUGS[m])
        for line in handler_lines(md, get(starts[m], starts[m + 1] - starts[m]), starts[m]):
            p(line)
    p(TABLE_HEAD)
    for m in range(0, 256, 4):
        p('\t\tdd\t' + ', '.join('Run_%s' % format(m + k, '08b') for k in range(4)))
    p(ROUTINES)


HEADER = r"""; gfxcomp8.asm -- 32x32 compressed sprite blitter for 640 byte wide buffers
;
; Generated once by gen_gfxcomp8.py from GLOAD.EXE 0x1b988-0x1e5a4; assembles
; with Open Watcom wasm to the original bytes (relocations aside).
;
; Image format (see notes/gfxcomp8.md):
;   +0   32 x UWORD  offset of each row's data from +64 (not used here)
;   +64  32 rows, each 4 groups of 8 pixels: one mask byte (bit 7 = leftmost
;        pixel, 1 = opaque) followed by one byte per set bit, left to right.
;
; Run handler for mask M: in esi = pixel bytes of the group, edi = destination
; of its 8 pixels.  Copies the opaque pixels, leaves the others alone, and
; returns with esi past the pixel bytes and edi + 8.  Destroys eax (and the
; flags); ebx, ecx, edx are untouched.
;
; The original was TASM in one pass: the forward "jmp" in each routine was
; given 5 bytes and came out as a short jump plus three nops.

		.386
		.model	flat

_TEXT		segment dword public use32 'CODE'
		assume	cs:_TEXT, ds:FLAT

		public	BlitComp8Sprite32x32_
		public	BlitComp8SSprite32x32_

ROWSKIP		equ	640-32		; buffer stride minus the 32 bytes the handlers moved

; the 256 run handlers (0x1b988), in mask order
"""

TABLE_HEAD = r"""
; jump table, indexed by the mask byte (0x1cf6c)
RunTable	label	dword"""

ROUTINES = r"""
; void BlitComp8Sprite32x32(UBYTE *image /* eax */, UBYTE *dest /* edx */)
; Draws the sprite at dest, a pixel in a 640 byte wide buffer; transparent
; pixels leave the buffer as it was.  Saves every register it uses.
BlitComp8Sprite32x32_ proc near
		push	eax
		push	ebx
		push	ecx
		push	esi
		push	edi
		mov	ebx, 0			; only bl changes below: ebx*4 indexes RunTable
		mov	esi, eax
		mov	edi, edx
		add	esi, 64			; skip the row offset table
		jmp	short DrawRows
		nop
		nop
		nop
DrawRows:
		rept	32
		rept	4
		mov	bl, [esi]
		inc	esi
		call	RunTable[ebx*4]
		endm
		add	edi, ROWSKIP
		endm
		pop	edi
		pop	esi
		pop	ecx
		pop	ebx
		pop	eax
		ret
BlitComp8Sprite32x32_ endp

; void BlitComp8SSprite32x32(UBYTE *image /* eax */, UBYTE *dest /* edx */)
; "Solid" version: zeroes each 8 pixel group before drawing it, so the
; transparent pixels come out as colour 0 and the whole 32x32 square is
; replaced.
BlitComp8SSprite32x32_ proc near
		push	eax
		push	ebx
		push	ecx
		push	esi
		push	edi
		mov	ebx, 0
		mov	esi, eax
		mov	edi, edx
		add	esi, 64
		jmp	short SolidRows
		nop
		nop
		nop
SolidRows:
		rept	32
		rept	4
		mov	bl, [esi]
		inc	esi
		mov	dword ptr [edi], 0
		mov	dword ptr [edi+4], 0
		call	RunTable[ebx*4]
		endm
		add	edi, ROWSKIP
		endm
		pop	edi
		pop	esi
		pop	ecx
		pop	ebx
		pop	eax
		ret
BlitComp8SSprite32x32_ endp

_TEXT		ends
		end"""

if __name__ == '__main__':
    main()
