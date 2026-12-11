; gfxcomp8.asm -- 32x32 compressed sprite blitter for 640 byte wide buffers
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

Run_00000000:				; ........  0 pixels
		add	edi, 8
		ret
Run_00000001:				; .......#  1 pixel
		mov	ah, [esi]
		mov	[edi+7], ah
		inc	esi
		add	edi, 8
		ret
Run_00000010:				; ......#.  1 pixel
		mov	ah, [esi]
		mov	[edi+6], ah
		inc	esi
		add	edi, 8
		ret
Run_00000011:				; ......##  2 pixels
		mov	ax, [esi]
		mov	[edi+6], ax
		add	esi, 2
		add	edi, 8
		ret
Run_00000100:				; .....#..  1 pixel
		mov	ah, [esi]
		mov	[edi+5], ah
		inc	esi
		add	edi, 8
		ret
Run_00000101:				; .....#.#  2 pixels
		mov	ax, [esi]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00000110:				; .....##.  2 pixels
		mov	ax, [esi]
		mov	[edi+5], ax
		add	esi, 2
		add	edi, 8
		ret
Run_00000111:				; .....###  3 pixels
		mov	ax, [esi]
		mov	[edi+5], ax
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00001000:				; ....#...  1 pixel
		mov	ah, [esi]
		mov	[edi+4], ah
		inc	esi
		add	edi, 8
		ret
Run_00001001:				; ....#..#  2 pixels
		mov	ax, [esi]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00001010:				; ....#.#.  2 pixels
		mov	ax, [esi]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00001011:				; ....#.##  3 pixels
		mov	ah, [esi]
		mov	[edi+4], ah
		mov	ax, [esi+1]
		mov	[edi+6], ax
		add	esi, 3
		add	edi, 8
		ret
Run_00001100:				; ....##..  2 pixels
		mov	ax, [esi]
		mov	[edi+4], ax
		add	esi, 2
		add	edi, 8
		ret
Run_00001101:				; ....##.#  3 pixels
		mov	ax, [esi]
		mov	[edi+4], ax
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00001110:				; ....###.  3 pixels
		mov	ax, [esi]
		mov	[edi+4], ax
		mov	ah, [esi+2]
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00001111:				; ....####  4 pixels
		mov	eax, [esi]
		mov	[edi+4], eax
		add	esi, 4
		add	edi, 8
		ret
Run_00010000:				; ...#....  1 pixel
		mov	ah, [esi]
		mov	[edi+3], ah
		inc	esi
		add	edi, 8
		ret
Run_00010001:				; ...#...#  2 pixels
		mov	ax, [esi]
		mov	[edi+3], al
		mov	[edi+7], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00010010:				; ...#..#.  2 pixels
		mov	ax, [esi]
		mov	[edi+3], al
		mov	[edi+6], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00010011:				; ...#..##  3 pixels
		mov	ah, [esi]
		mov	[edi+3], ah
		mov	ax, [esi+1]
		mov	[edi+6], ax
		add	esi, 3
		add	edi, 8
		ret
Run_00010100:				; ...#.#..  2 pixels
		mov	ax, [esi]
		mov	[edi+3], al
		mov	[edi+5], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00010101:				; ...#.#.#  3 pixels
		mov	ax, [esi]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00010110:				; ...#.##.  3 pixels
		mov	ah, [esi]
		mov	[edi+3], ah
		mov	ax, [esi+1]
		mov	[edi+5], ax
		add	esi, 3
		add	edi, 8
		ret
Run_00010111:				; ...#.###  4 pixels
		mov	ax, [esi]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_00011000:				; ...##...  2 pixels
		mov	ax, [esi]
		mov	[edi+3], ax
		add	esi, 2
		add	edi, 8
		ret
Run_00011001:				; ...##..#  3 pixels
		mov	ax, [esi]
		mov	[edi+3], ax
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00011010:				; ...##.#.  3 pixels
		mov	ax, [esi]
		mov	[edi+3], ax
		mov	ah, [esi+2]
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00011011:				; ...##.##  4 pixels
		mov	ax, [esi]
		mov	[edi+3], ax
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_00011100:				; ...###..  3 pixels
		mov	ax, [esi]
		mov	[edi+3], ax
		mov	ah, [esi+2]
		mov	[edi+5], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00011101:				; ...###.#  4 pixels
		mov	ax, [esi]
		mov	[edi+3], ax
		mov	ax, [esi+2]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_00011110:				; ...####.  4 pixels
		mov	eax, [esi]
		mov	[edi+3], eax
		add	esi, 4
		add	edi, 8
		ret
Run_00011111:				; ...#####  5 pixels
		mov	eax, [esi]
		mov	[edi+3], eax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_00100000:				; ..#.....  1 pixel
		mov	ah, [esi]
		mov	[edi+2], ah
		inc	esi
		add	edi, 8
		ret
Run_00100001:				; ..#....#  2 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+7], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00100010:				; ..#...#.  2 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+6], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00100011:				; ..#...##  3 pixels
		mov	ah, [esi]
		mov	[edi+2], ah
		mov	ax, [esi+1]
		mov	[edi+6], ax
		add	esi, 3
		add	edi, 8
		ret
Run_00100100:				; ..#..#..  2 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+5], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00100101:				; ..#..#.#  3 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+5], ah
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00100110:				; ..#..##.  3 pixels
		mov	ah, [esi]
		mov	[edi+2], ah
		mov	ax, [esi+1]
		mov	[edi+5], ax
		add	esi, 3
		add	edi, 8
		ret
Run_00100111:				; ..#..###  4 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+5], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_00101000:				; ..#.#...  2 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+4], ah
		add	esi, 2
		add	edi, 8
		ret
Run_00101001:				; ..#.#..#  3 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00101010:				; ..#.#.#.  3 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ah, [esi+2]
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00101011:				; ..#.#.##  4 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_00101100:				; ..#.##..  3 pixels
		mov	ah, [esi]
		mov	[edi+2], ah
		mov	ax, [esi+1]
		mov	[edi+4], ax
		add	esi, 3
		add	edi, 8
		ret
Run_00101101:				; ..#.##.#  4 pixels
		mov	ah, [esi]
		mov	[edi+2], ah
		mov	ax, [esi+1]
		mov	[edi+4], ax
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_00101110:				; ..#.###.  4 pixels
		mov	ax, [esi]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_00101111:				; ..#.####  5 pixels
		mov	ah, [esi]
		mov	[edi+2], ah
		mov	eax, [esi+1]
		mov	[edi+4], eax
		add	esi, 5
		add	edi, 8
		ret
Run_00110000:				; ..##....  2 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		add	esi, 2
		add	edi, 8
		ret
Run_00110001:				; ..##...#  3 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00110010:				; ..##..#.  3 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ah, [esi+2]
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00110011:				; ..##..##  4 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_00110100:				; ..##.#..  3 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ah, [esi+2]
		mov	[edi+5], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00110101:				; ..##.#.#  4 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ax, [esi+2]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_00110110:				; ..##.##.  4 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_00110111:				; ..##.###  5 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ax, [esi+2]
		mov	[edi+5], ax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_00111000:				; ..###...  3 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ah, [esi+2]
		mov	[edi+4], ah
		add	esi, 3
		add	edi, 8
		ret
Run_00111001:				; ..###..#  4 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ax, [esi+2]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_00111010:				; ..###.#.  4 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ax, [esi+2]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_00111011:				; ..###.##  5 pixels
		mov	ax, [esi]
		mov	[edi+2], ax
		mov	ah, [esi+2]
		mov	[edi+4], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_00111100:				; ..####..  4 pixels
		mov	eax, [esi]
		mov	[edi+2], eax
		add	esi, 4
		add	edi, 8
		ret
Run_00111101:				; ..####.#  5 pixels
		mov	eax, [esi]
		mov	[edi+2], eax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_00111110:				; ..#####.  5 pixels
		mov	eax, [esi]
		mov	[edi+2], eax
		mov	ah, [esi+4]
		mov	[edi+6], ah
		add	esi, 5
		add	edi, 8
		ret
Run_00111111:				; ..######  6 pixels
		mov	eax, [esi]
		mov	[edi+2], eax
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_01000000:				; .#......  1 pixel
		mov	al, [esi]
		mov	[edi+1], al
		inc	esi
		add	edi, 8
		ret
Run_01000001:				; .#.....#  2 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+7], ah
		add	esi, 2
		add	edi, 8
		ret
Run_01000010:				; .#....#.  2 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+6], ah
		add	esi, 2
		add	edi, 8
		ret
Run_01000011:				; .#....##  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+6], ax
		add	esi, 3
		add	edi, 8
		ret
Run_01000100:				; .#...#..  2 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+5], ah
		add	esi, 2
		add	edi, 8
		ret
Run_01000101:				; .#...#.#  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_01000110:				; .#...##.  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+5], ax
		add	esi, 3
		add	edi, 8
		ret
Run_01000111:				; .#...###  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+5], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01001000:				; .#..#...  2 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+4], ah
		add	esi, 2
		add	edi, 8
		ret
Run_01001001:				; .#..#..#  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_01001010:				; .#..#.#.  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_01001011:				; .#..#.##  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+4], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01001100:				; .#..##..  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+4], ax
		add	esi, 3
		add	edi, 8
		ret
Run_01001101:				; .#..##.#  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+4], ah
		mov	ax, [esi+2]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01001110:				; .#..###.  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+4], ah
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01001111:				; .#..####  5 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	eax, [esi+1]
		mov	[edi+4], eax
		add	esi, 5
		add	edi, 8
		ret
Run_01010000:				; .#.#....  2 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+3], ah
		add	esi, 2
		add	edi, 8
		ret
Run_01010001:				; .#.#...#  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_01010010:				; .#.#..#.  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_01010011:				; .#.#..##  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+3], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01010100:				; .#.#.#..  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+5], ah
		add	esi, 3
		add	edi, 8
		ret
Run_01010101:				; .#.#.#.#  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+3], ah
		mov	ax, [esi+2]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01010110:				; .#.#.##.  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+3], ah
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01010111:				; .#.#.###  5 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_01011000:				; .#.##...  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		add	esi, 3
		add	edi, 8
		ret
Run_01011001:				; .#.##..#  4 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01011010:				; .#.##.#.  4 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ah, [esi+3]
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01011011:				; .#.##.##  5 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_01011100:				; .#.###..  4 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+3], ah
		mov	ax, [esi+2]
		mov	[edi+4], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01011101:				; .#.###.#  5 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+3], ah
		mov	ax, [esi+2]
		mov	[edi+4], ax
		mov	al, [esi+4]
		mov	[edi+7], al
		add	esi, 5
		add	edi, 8
		ret
Run_01011110:				; .#.####.  5 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	eax, [esi+1]
		mov	[edi+3], eax
		add	esi, 5
		add	edi, 8
		ret
Run_01011111:				; .#.#####  6 pixels
		mov	ax, [esi]
		mov	[edi+1], al
		mov	[edi+3], ah
		mov	eax, [esi+2]
		mov	[edi+4], eax
		add	esi, 6
		add	edi, 8
		ret
Run_01100000:				; .##.....  2 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		add	esi, 2
		add	edi, 8
		ret
Run_01100001:				; .##....#  3 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	al, [esi+2]
		mov	[edi+7], al
		add	esi, 3
		add	edi, 8
		ret
Run_01100010:				; .##...#.  3 pixels
		; BUG: pixel 6 gets source byte 1 again instead of byte 2
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	al, [esi+1]
		mov	[edi+6], al
		add	esi, 3
		add	edi, 8
		ret
Run_01100011:				; .##...##  4 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01100100:				; .##..#..  3 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	al, [esi+2]
		mov	[edi+5], al
		add	esi, 3
		add	edi, 8
		ret
Run_01100101:				; .##..#.#  4 pixels
		; BUG: reads the second word from [esi+1], not [esi+2]: pixel 5 = byte 1, pixel 7 = byte 2 (byte 3 is skipped)
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+1]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01100110:				; .##..##.  4 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01100111:				; .##..###  5 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	al, [esi+2]
		mov	[edi+5], al
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_01101000:				; .##.#...  3 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ah, [esi+2]
		mov	[edi+4], ah
		add	esi, 3
		add	edi, 8
		ret
Run_01101001:				; .##.#..#  4 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+2]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01101010:				; .##.#.#.  4 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+2]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01101011:				; .##.#.##  5 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	al, [esi+2]
		mov	[edi+4], al
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_01101100:				; .##.##..  4 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+2]
		mov	[edi+4], ax
		add	esi, 4
		add	edi, 8
		ret
Run_01101101:				; .##.##.#  5 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+2]
		mov	[edi+4], ax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_01101110:				; .##.###.  5 pixels
		; BUG: loads pixel 4 from [edi+2] (the destination, just written with byte 1) instead of [esi+2]
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ah, [edi+2]
		mov	[edi+4], ah
		mov	ax, [esi+3]
		mov	[edi+5], ax
		add	esi, 5
		add	edi, 8
		ret
Run_01101111:				; .##.####  6 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	eax, [esi+2]
		mov	[edi+4], eax
		add	esi, 6
		add	edi, 8
		ret
Run_01110000:				; .###....  3 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		add	esi, 3
		add	edi, 8
		ret
Run_01110001:				; .###...#  4 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01110010:				; .###..#.  4 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01110011:				; .###..##  5 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_01110100:				; .###.#..  4 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+5], ah
		add	esi, 4
		add	edi, 8
		ret
Run_01110101:				; .###.#.#  5 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_01110110:				; .###.##.  5 pixels
		mov	al, [esi]
		mov	[edi+1], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+5], ax
		add	esi, 5
		add	edi, 8
		ret
Run_01110111:				; .###.###  6 pixels
		mov	ax, [esi]
		mov	[edi+1], ax
		mov	ax, [esi+2]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_01111000:				; .####...  4 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		add	esi, 4
		add	edi, 8
		ret
Run_01111001:				; .####..#  5 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		mov	al, [esi+4]
		mov	[edi+7], al
		add	esi, 5
		add	edi, 8
		ret
Run_01111010:				; .####.#.  5 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		mov	al, [esi+4]
		mov	[edi+6], al
		add	esi, 5
		add	edi, 8
		ret
Run_01111011:				; .####.##  6 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_01111100:				; .#####..  5 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		mov	al, [esi+4]
		mov	[edi+5], al
		add	esi, 5
		add	edi, 8
		ret
Run_01111101:				; .#####.#  6 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		mov	ax, [esi+4]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_01111110:				; .######.  6 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		mov	ax, [esi+4]
		mov	[edi+5], ax
		add	esi, 6
		add	edi, 8
		ret
Run_01111111:				; .#######  7 pixels
		mov	eax, [esi]
		mov	[edi+1], eax
		mov	ax, [esi+4]
		mov	[edi+5], ax
		mov	al, [esi+6]
		mov	[edi+7], al
		add	esi, 7
		add	edi, 8
		ret
Run_10000000:				; #.......  1 pixel
		mov	al, [esi]
		mov	[edi], al
		inc	esi
		add	edi, 8
		ret
Run_10000001:				; #......#  2 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+7], ah
		add	esi, 2
		add	edi, 8
		ret
Run_10000010:				; #.....#.  2 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+6], ah
		add	esi, 2
		add	edi, 8
		ret
Run_10000011:				; #.....##  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+6], ax
		add	esi, 3
		add	edi, 8
		ret
Run_10000100:				; #....#..  2 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+5], ah
		add	esi, 2
		add	edi, 8
		ret
Run_10000101:				; #....#.#  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10000110:				; #....##.  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+5], ax
		add	esi, 3
		add	edi, 8
		ret
Run_10000111:				; #....###  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+5], ax
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10001000:				; #...#...  2 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+4], ah
		add	esi, 2
		add	edi, 8
		ret
Run_10001001:				; #...#..#  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10001010:				; #...#.#.  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10001011:				; #...#.##  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+4], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_10001100:				; #...##..  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+4], ax
		add	esi, 3
		add	edi, 8
		ret
Run_10001101:				; #...##.#  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+4], ax
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10001110:				; #...###.  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+4], ax
		mov	ah, [esi+3]
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10001111:				; #...####  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	eax, [esi+1]
		mov	[edi+4], eax
		add	esi, 5
		add	edi, 8
		ret
Run_10010000:				; #..#....  2 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+3], ah
		add	esi, 2
		add	edi, 8
		ret
Run_10010001:				; #..#...#  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10010010:				; #..#..#.  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10010011:				; #..#..##  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+3], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_10010100:				; #..#.#..  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+5], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10010101:				; #..#.#.#  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10010110:				; #..#.##.  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+3], ah
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_10010111:				; #..#.###  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_10011000:				; #..##...  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		add	esi, 3
		add	edi, 8
		ret
Run_10011001:				; #..##..#  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10011010:				; #..##.#.  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ah, [esi+3]
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10011011:				; #..##.##  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_10011100:				; #..###..  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ah, [esi+3]
		mov	[edi+5], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10011101:				; #..###.#  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+3], ax
		mov	ax, [esi+3]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_10011110:				; #..####.  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	eax, [esi+1]
		mov	[edi+3], eax
		add	esi, 5
		add	edi, 8
		ret
Run_10011111:				; #..#####  6 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	eax, [esi+1]
		mov	[edi+3], eax
		mov	ah, [esi+5]
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_10100000:				; #.#.....  2 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+2], ah
		add	esi, 2
		add	edi, 8
		ret
Run_10100001:				; #.#....#  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10100010:				; #.#...#.  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10100011:				; #.#...##  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+2], ah
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_10100100:				; #.#..#..  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+5], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10100101:				; #.#..#.#  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+5], ah
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10100110:				; #.#..##.  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+2], ah
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_10100111:				; #.#..###  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+5], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_10101000:				; #.#.#...  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+4], ah
		add	esi, 3
		add	edi, 8
		ret
Run_10101001:				; #.#.#..#  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10101010:				; #.#.#.#.  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ah, [esi+3]
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10101011:				; #.#.#.##  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_10101100:				; #.#.##..  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+2], ah
		mov	ax, [esi+2]
		mov	[edi+4], ax
		add	esi, 4
		add	edi, 8
		ret
Run_10101101:				; #.#.##.#  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+2], ah
		mov	ax, [esi+2]
		mov	[edi+4], ax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_10101110:				; #.#.###.  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ax, [esi+3]
		mov	[edi+5], ax
		add	esi, 5
		add	edi, 8
		ret
Run_10101111:				; #.#.####  6 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ah, [esi+1]
		mov	[edi+2], ah
		mov	eax, [esi+2]
		mov	[edi+4], eax
		add	esi, 6
		add	edi, 8
		ret
Run_10110000:				; #.##....  3 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		add	esi, 3
		add	edi, 8
		ret
Run_10110001:				; #.##...#  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10110010:				; #.##..#.  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10110011:				; #.##..##  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_10110100:				; #.##.#..  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+5], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10110101:				; #.##.#.#  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_10110110:				; #.##.##.  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+5], ax
		add	esi, 5
		add	edi, 8
		ret
Run_10110111:				; #.##.###  6 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+5], ax
		mov	ah, [esi+5]
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_10111000:				; #.###...  4 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+4], ah
		add	esi, 4
		add	edi, 8
		ret
Run_10111001:				; #.###..#  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_10111010:				; #.###.#.  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ax, [esi+3]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 5
		add	edi, 8
		ret
Run_10111011:				; #.###.##  6 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	ax, [esi+1]
		mov	[edi+2], ax
		mov	ah, [esi+3]
		mov	[edi+4], ah
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_10111100:				; #.####..  5 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	eax, [esi+1]
		mov	[edi+2], eax
		add	esi, 5
		add	edi, 8
		ret
Run_10111101:				; #.####.#  6 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	eax, [esi+1]
		mov	[edi+2], eax
		mov	ah, [esi+5]
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_10111110:				; #.#####.  6 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	eax, [esi+1]
		mov	[edi+2], eax
		mov	ah, [esi+5]
		mov	[edi+6], ah
		add	esi, 6
		add	edi, 8
		ret
Run_10111111:				; #.######  7 pixels
		mov	al, [esi]
		mov	[edi], al
		mov	eax, [esi+1]
		mov	[edi+2], eax
		mov	ax, [esi+5]
		mov	[edi+6], ax
		add	esi, 7
		add	edi, 8
		ret
Run_11000000:				; ##......  2 pixels
		mov	ax, [esi]
		mov	[edi], ax
		add	esi, 2
		add	edi, 8
		ret
Run_11000001:				; ##.....#  3 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+7], ah
		add	esi, 3
		add	edi, 8
		ret
Run_11000010:				; ##....#.  3 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+6], ah
		add	esi, 3
		add	edi, 8
		ret
Run_11000011:				; ##....##  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+6], ax
		add	esi, 4
		add	edi, 8
		ret
Run_11000100:				; ##...#..  3 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+5], ah
		add	esi, 3
		add	edi, 8
		ret
Run_11000101:				; ##...#.#  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11000110:				; ##...##.  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+5], ax
		add	esi, 4
		add	edi, 8
		ret
Run_11000111:				; ##...###  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+5], ax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11001000:				; ##..#...  3 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+4], ah
		add	esi, 3
		add	edi, 8
		ret
Run_11001001:				; ##..#..#  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11001010:				; ##..#.#.  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11001011:				; ##..#.##  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+4], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_11001100:				; ##..##..  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+4], ax
		add	esi, 4
		add	edi, 8
		ret
Run_11001101:				; ##..##.#  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+4], ax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11001110:				; ##..###.  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+4], ax
		mov	ah, [esi+4]
		mov	[edi+6], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11001111:				; ##..####  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	eax, [esi+2]
		mov	[edi+4], eax
		add	esi, 6
		add	edi, 8
		ret
Run_11010000:				; ##.#....  3 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+3], ah
		add	esi, 3
		add	edi, 8
		ret
Run_11010001:				; ##.#...#  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11010010:				; ##.#..#.  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], al
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11010011:				; ##.#..##  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+3], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_11010100:				; ##.#.#..  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], al
		mov	[edi+5], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11010101:				; ##.#.#.#  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11010110:				; ##.#.##.  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+3], ah
		mov	ax, [esi+3]
		mov	[edi+5], ax
		add	esi, 5
		add	edi, 8
		ret
Run_11010111:				; ##.#.###  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], al
		mov	[edi+5], ah
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11011000:				; ##.##...  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], ax
		add	esi, 4
		add	edi, 8
		ret
Run_11011001:				; ##.##..#  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], ax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11011010:				; ##.##.#.  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], ax
		mov	ah, [esi+4]
		mov	[edi+6], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11011011:				; ##.##.##  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], ax
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11011100:				; ##.###..  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], ax
		mov	ah, [esi+4]
		mov	[edi+5], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11011101:				; ##.###.#  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+3], ax
		mov	ax, [esi+4]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_11011110:				; ##.####.  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	eax, [esi+2]
		mov	[edi+3], eax
		add	esi, 6
		add	edi, 8
		ret
Run_11011111:				; ##.#####  7 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	eax, [esi+2]
		mov	[edi+3], eax
		mov	ah, [esi+6]
		mov	[edi+7], ah
		add	esi, 7
		add	edi, 8
		ret
Run_11100000:				; ###.....  3 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+2], ah
		add	esi, 3
		add	edi, 8
		ret
Run_11100001:				; ###....#  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+7], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11100010:				; ###...#.  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+6], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11100011:				; ###...##  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+2], ah
		mov	ax, [esi+3]
		mov	[edi+6], ax
		add	esi, 5
		add	edi, 8
		ret
Run_11100100:				; ###..#..  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+5], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11100101:				; ###..#.#  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+5], ah
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11100110:				; ###..##.  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+2], ah
		mov	ax, [esi+3]
		mov	[edi+5], ax
		add	esi, 5
		add	edi, 8
		ret
Run_11100111:				; ###..###  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+5], ah
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11101000:				; ###.#...  4 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+4], ah
		add	esi, 4
		add	edi, 8
		ret
Run_11101001:				; ###.#..#  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11101010:				; ###.#.#.  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ah, [esi+4]
		mov	[edi+6], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11101011:				; ###.#.##  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11101100:				; ###.##..  5 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+2], ah
		mov	ax, [esi+3]
		mov	[edi+4], ax
		add	esi, 5
		add	edi, 8
		ret
Run_11101101:				; ###.##.#  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+2], ah
		mov	ax, [esi+3]
		mov	[edi+4], ax
		mov	ah, [esi+5]
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_11101110:				; ###.###.  6 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ax, [esi+2]
		mov	[edi+2], al
		mov	[edi+4], ah
		mov	ax, [esi+4]
		mov	[edi+5], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11101111:				; ###.####  7 pixels
		mov	ax, [esi]
		mov	[edi], ax
		mov	ah, [esi+2]
		mov	[edi+2], ah
		mov	eax, [esi+3]
		mov	[edi+4], eax
		add	esi, 7
		add	edi, 8
		ret
Run_11110000:				; ####....  4 pixels
		mov	eax, [esi]
		mov	[edi], eax
		add	esi, 4
		add	edi, 8
		ret
Run_11110001:				; ####...#  5 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ah, [esi+4]
		mov	[edi+7], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11110010:				; ####..#.  5 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ah, [esi+4]
		mov	[edi+6], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11110011:				; ####..##  6 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+6], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11110100:				; ####.#..  5 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ah, [esi+4]
		mov	[edi+5], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11110101:				; ####.#.#  6 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+5], al
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_11110110:				; ####.##.  6 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+5], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11110111:				; ####.###  7 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+5], ax
		mov	ah, [esi+6]
		mov	[edi+7], ah
		add	esi, 7
		add	edi, 8
		ret
Run_11111000:				; #####...  5 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ah, [esi+4]
		mov	[edi+4], ah
		add	esi, 5
		add	edi, 8
		ret
Run_11111001:				; #####..#  6 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+4], al
		mov	[edi+7], ah
		add	esi, 6
		add	edi, 8
		ret
Run_11111010:				; #####.#.  6 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+4], al
		mov	[edi+6], ah
		add	esi, 6
		add	edi, 8
		ret
Run_11111011:				; #####.##  7 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ah, [esi+4]
		mov	[edi+4], ah
		mov	ax, [esi+5]
		mov	[edi+6], ax
		add	esi, 7
		add	edi, 8
		ret
Run_11111100:				; ######..  6 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+4], ax
		add	esi, 6
		add	edi, 8
		ret
Run_11111101:				; ######.#  7 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+4], ax
		mov	ah, [esi+6]
		mov	[edi+7], ah
		add	esi, 7
		add	edi, 8
		ret
Run_11111110:				; #######.  7 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	ax, [esi+4]
		mov	[edi+4], ax
		mov	ah, [esi+6]
		mov	[edi+6], ah
		add	esi, 7
		add	edi, 8
		ret
Run_11111111:				; ########  8 pixels
		mov	eax, [esi]
		mov	[edi], eax
		mov	eax, [esi+4]
		mov	[edi+4], eax
		add	esi, 8
		add	edi, 8
		ret

; jump table, indexed by the mask byte (0x1cf6c)
RunTable	label	dword
		dd	Run_00000000, Run_00000001, Run_00000010, Run_00000011
		dd	Run_00000100, Run_00000101, Run_00000110, Run_00000111
		dd	Run_00001000, Run_00001001, Run_00001010, Run_00001011
		dd	Run_00001100, Run_00001101, Run_00001110, Run_00001111
		dd	Run_00010000, Run_00010001, Run_00010010, Run_00010011
		dd	Run_00010100, Run_00010101, Run_00010110, Run_00010111
		dd	Run_00011000, Run_00011001, Run_00011010, Run_00011011
		dd	Run_00011100, Run_00011101, Run_00011110, Run_00011111
		dd	Run_00100000, Run_00100001, Run_00100010, Run_00100011
		dd	Run_00100100, Run_00100101, Run_00100110, Run_00100111
		dd	Run_00101000, Run_00101001, Run_00101010, Run_00101011
		dd	Run_00101100, Run_00101101, Run_00101110, Run_00101111
		dd	Run_00110000, Run_00110001, Run_00110010, Run_00110011
		dd	Run_00110100, Run_00110101, Run_00110110, Run_00110111
		dd	Run_00111000, Run_00111001, Run_00111010, Run_00111011
		dd	Run_00111100, Run_00111101, Run_00111110, Run_00111111
		dd	Run_01000000, Run_01000001, Run_01000010, Run_01000011
		dd	Run_01000100, Run_01000101, Run_01000110, Run_01000111
		dd	Run_01001000, Run_01001001, Run_01001010, Run_01001011
		dd	Run_01001100, Run_01001101, Run_01001110, Run_01001111
		dd	Run_01010000, Run_01010001, Run_01010010, Run_01010011
		dd	Run_01010100, Run_01010101, Run_01010110, Run_01010111
		dd	Run_01011000, Run_01011001, Run_01011010, Run_01011011
		dd	Run_01011100, Run_01011101, Run_01011110, Run_01011111
		dd	Run_01100000, Run_01100001, Run_01100010, Run_01100011
		dd	Run_01100100, Run_01100101, Run_01100110, Run_01100111
		dd	Run_01101000, Run_01101001, Run_01101010, Run_01101011
		dd	Run_01101100, Run_01101101, Run_01101110, Run_01101111
		dd	Run_01110000, Run_01110001, Run_01110010, Run_01110011
		dd	Run_01110100, Run_01110101, Run_01110110, Run_01110111
		dd	Run_01111000, Run_01111001, Run_01111010, Run_01111011
		dd	Run_01111100, Run_01111101, Run_01111110, Run_01111111
		dd	Run_10000000, Run_10000001, Run_10000010, Run_10000011
		dd	Run_10000100, Run_10000101, Run_10000110, Run_10000111
		dd	Run_10001000, Run_10001001, Run_10001010, Run_10001011
		dd	Run_10001100, Run_10001101, Run_10001110, Run_10001111
		dd	Run_10010000, Run_10010001, Run_10010010, Run_10010011
		dd	Run_10010100, Run_10010101, Run_10010110, Run_10010111
		dd	Run_10011000, Run_10011001, Run_10011010, Run_10011011
		dd	Run_10011100, Run_10011101, Run_10011110, Run_10011111
		dd	Run_10100000, Run_10100001, Run_10100010, Run_10100011
		dd	Run_10100100, Run_10100101, Run_10100110, Run_10100111
		dd	Run_10101000, Run_10101001, Run_10101010, Run_10101011
		dd	Run_10101100, Run_10101101, Run_10101110, Run_10101111
		dd	Run_10110000, Run_10110001, Run_10110010, Run_10110011
		dd	Run_10110100, Run_10110101, Run_10110110, Run_10110111
		dd	Run_10111000, Run_10111001, Run_10111010, Run_10111011
		dd	Run_10111100, Run_10111101, Run_10111110, Run_10111111
		dd	Run_11000000, Run_11000001, Run_11000010, Run_11000011
		dd	Run_11000100, Run_11000101, Run_11000110, Run_11000111
		dd	Run_11001000, Run_11001001, Run_11001010, Run_11001011
		dd	Run_11001100, Run_11001101, Run_11001110, Run_11001111
		dd	Run_11010000, Run_11010001, Run_11010010, Run_11010011
		dd	Run_11010100, Run_11010101, Run_11010110, Run_11010111
		dd	Run_11011000, Run_11011001, Run_11011010, Run_11011011
		dd	Run_11011100, Run_11011101, Run_11011110, Run_11011111
		dd	Run_11100000, Run_11100001, Run_11100010, Run_11100011
		dd	Run_11100100, Run_11100101, Run_11100110, Run_11100111
		dd	Run_11101000, Run_11101001, Run_11101010, Run_11101011
		dd	Run_11101100, Run_11101101, Run_11101110, Run_11101111
		dd	Run_11110000, Run_11110001, Run_11110010, Run_11110011
		dd	Run_11110100, Run_11110101, Run_11110110, Run_11110111
		dd	Run_11111000, Run_11111001, Run_11111010, Run_11111011
		dd	Run_11111100, Run_11111101, Run_11111110, Run_11111111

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
		end
