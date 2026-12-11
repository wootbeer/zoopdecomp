"""Convert Zoop .IMX pictures (PCX xor 0xAA) to PNG.

usage: python tools/imx2png.py FILE.IMX [FILE.PAL] [out.png]
Without a .PAL the PCX's own palette is used. Needs only the standard library.
"""
import sys, struct, zlib

def load_imx(path):
    d = bytes(b ^ 0xAA for b in open(path, 'rb').read())
    if d[0] != 10:
        raise ValueError('not an IMX file')
    x0, y0, x1, y1 = struct.unpack_from('<4H', d, 4)
    bpl = struct.unpack_from('<H', d, 66)[0]
    w, h = x1 - x0 + 1, y1 - y0 + 1
    out, p = bytearray(), 128
    while len(out) < bpl * h:
        c = d[p]; p += 1
        if c >= 0xC0:
            out += bytes([d[p]]) * (c & 0x3F); p += 1
        else:
            out.append(c)
    pix = b''.join(bytes(out[y * bpl:y * bpl + w]) for y in range(h))
    return w, h, pix, d[-768:]

def write_png(path, w, h, pix, pal):
    raw = b''.join(b'\0' + pix[y * w:(y + 1) * w] for y in range(h))
    def chunk(t, b):
        return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0))
                           + chunk(b'PLTE', pal) + chunk(b'IDAT', zlib.compress(raw)))

if __name__ == '__main__':
    w, h, pix, pal = load_imx(sys.argv[1])
    out = sys.argv[-1] if sys.argv[-1].lower().endswith('.png') else sys.argv[1].rsplit('.', 1)[0] + '.png'
    if len(sys.argv) > 2 and sys.argv[2].lower().endswith('.pal'):
        p = open(sys.argv[2], 'rb').read()[:768]
        pal = bytes(min(255, c * 255 // 63) for c in p)   # VGA 0-63 to 0-255
    write_png(out, w, h, pix, pal)
