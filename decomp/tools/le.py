"""Read a DOS/4GW LE executable: objects, pages and fixups.

usage: python le.py GLOAD.EXE      prints the header, objects and fixup counts

As a module: LE(path) gives .objects (list of dicts with base, size, flags, data)
and .fixups (dict: linear address of the fixup -> target linear address).
Objects are loaded at the bases the linker asked for (0x10000, 0x20000...).
"""
import struct, sys

class LE:
    def __init__(self, path):
        d = self.raw = open(path, 'rb').read()
        off = struct.unpack_from('<I', d, 0x3c)[0]
        if d[off:off + 2] != b'LE':
            raise ValueError('not an LE file')
        self.hoff = off
        h = lambda o, f='<I': struct.unpack_from(f, d, off + o)[0]
        self.page_size = h(0x28)
        self.last_page = h(0x2c)
        self.eip_obj, self.eip = h(0x18), h(0x1c)
        self.esp_obj, self.esp = h(0x20), h(0x24)
        obj_tab, nobj = h(0x40), h(0x44)
        page_tab = h(0x48)
        self.npages = h(0x14)
        fixpage_tab, fixrec_tab = h(0x68), h(0x6c)
        data_pages = h(0x80)
        self.objects = []
        for i in range(nobj):
            vsize, base, flags, pidx, pcnt, _ = struct.unpack_from('<6I', d, off + obj_tab + i * 24)
            self.objects.append(dict(n=i + 1, vsize=vsize, base=base, flags=flags, pidx=pidx, pcnt=pcnt))
        # page table: LE entries are 4 bytes, page number (big endian 24 bit) + flags
        pages = []
        for i in range(self.npages):
            e = d[off + page_tab + i * 4: off + page_tab + i * 4 + 4]
            pages.append(((e[0] << 16) | (e[1] << 8) | e[2], e[3]))
        self.pages = pages
        # load object data
        for o in self.objects:
            buf = bytearray(o['vsize'])
            for k in range(o['pcnt']):
                pn = o['pidx'] + k   # 1-based logical page
                num, fl = pages[pn - 1]
                foff = data_pages + (num - 1) * self.page_size
                size = self.last_page if pn == self.npages else self.page_size
                chunk = d[foff:foff + size]
                p = k * self.page_size
                n = max(0, min(len(chunk), len(buf) - p))
                buf[p:p + n] = chunk[:n]
            o['data'] = buf
        # fixups
        self.fixups = {}     # address -> target
        self.fixkinds = {}   # address -> source type
        fpt = [struct.unpack_from('<I', d, off + fixpage_tab + i * 4)[0] for i in range(self.npages + 1)]
        rec = off + fixrec_tab
        for o in self.objects:
            for k in range(o['pcnt']):
                pn = o['pidx'] + k
                p, end = rec + fpt[pn - 1], rec + fpt[pn]
                page_base = o['base'] + k * self.page_size
                while p < end:
                    src, flg = d[p], d[p + 1]; p += 2
                    if src & 0x20:
                        cnt = d[p]; p += 1
                        offs = None
                    else:
                        so = struct.unpack_from('<h', d, p)[0]; p += 2
                    if flg & 3 != 0:
                        raise ValueError('only internal fixups expected, flags %x' % flg)
                    if flg & 0x40:
                        tobj = struct.unpack_from('<H', d, p)[0]; p += 2
                    else:
                        tobj = d[p]; p += 1
                    stype = src & 0xf
                    if stype == 2:      # 16-bit selector, no offset
                        toff = 0
                    elif flg & 0x10:
                        toff = struct.unpack_from('<I', d, p)[0]; p += 4
                    else:
                        toff = struct.unpack_from('<H', d, p)[0]; p += 2
                    target = self.objects[tobj - 1]['base'] + toff
                    if src & 0x20:
                        for _ in range(cnt):
                            so = struct.unpack_from('<h', d, p)[0]; p += 2
                            self._add(page_base + so, target, stype)
                    else:
                        self._add(page_base + so, target, stype)

    def _add(self, addr, target, stype):
        self.fixups[addr] = target
        self.fixkinds[addr] = stype

    def obj_at(self, addr):
        for o in self.objects:
            if o['base'] <= addr < o['base'] + o['vsize']:
                return o
        return None

    def read(self, addr, n):
        o = self.obj_at(addr)
        a = addr - o['base']
        return bytes(o['data'][a:a + n])

if __name__ == '__main__':
    le = LE(sys.argv[1])
    print('entry obj %d eip %#x  stack obj %d esp %#x  pages %d' % (le.eip_obj, le.eip, le.esp_obj, le.esp, le.npages))
    for o in le.objects:
        print('obj %d base %#08x vsize %#08x flags %#06x pages %d..%d' % (o['n'], o['base'], o['vsize'], o['flags'], o['pidx'], o['pidx'] + o['pcnt'] - 1))
    kinds = {}
    for k in le.fixkinds.values(): kinds[k] = kinds.get(k, 0) + 1
    print('fixups', len(le.fixups), kinds)
