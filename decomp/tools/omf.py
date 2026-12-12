"""Minimal reader for 32-bit OMF object files from Watcom.

OMF(path).code   bytes of the _TEXT segment
          .relocs set of offsets in _TEXT covered by a fixup (4 bytes each)
          .funcs  {name: offset} public and local symbols in _TEXT

COMDAT code (out-of-line copies of C++ inline functions) is appended to .code
after _TEXT, each 16-byte aligned as the linker places it, and named in .funcs.
"""
import struct

class OMF:
    def __init__(self, path):
        d = open(path, 'rb').read()
        self.lnames, self.segs, self.exts = [None], [None], [None]
        self.code = bytearray()
        self.relocs = set()
        self.funcs = {}
        text = None
        last = None   # (segindex, offset) of last LEDATA
        comdats = []  # (name, data, reloc offsets)
        p = 0
        while p < len(d):
            typ = d[p]; ln = struct.unpack_from('<H', d, p + 1)[0]
            body = d[p + 3:p + 3 + ln - 1]
            p += 3 + ln
            q = 0
            def idx():
                nonlocal q
                b = body[q]; q += 1
                if b & 0x80:
                    b = ((b & 0x7f) << 8) | body[q]; q += 1
                return b
            if typ == 0x96:
                while q < len(body):
                    n = body[q]; self.lnames.append(body[q + 1:q + 1 + n].decode('latin-1')); q += 1 + n
            elif typ in (0x98, 0x99):
                attr = body[q]; q += 1
                size = struct.unpack_from('<I' if typ == 0x99 else '<H', body, q)[0]
                q += 4 if typ == 0x99 else 2
                name = self.lnames[idx()]
                self.segs.append(name)
                if name == '_TEXT':
                    text = len(self.segs) - 1
                    self.code = bytearray(size)
            elif typ in (0x8c, 0xb4):
                while q < len(body):
                    n = body[q]; self.exts.append(body[q + 1:q + 1 + n].decode('latin-1')); q += 1 + n
                    idx()
            elif typ in (0x90, 0x91, 0xb6, 0xb7):
                grp = idx(); seg = idx()
                if seg == 0: q += 2
                while q < len(body):
                    n = body[q]; name = body[q + 1:q + 1 + n].decode('latin-1'); q += 1 + n
                    off = struct.unpack_from('<I' if typ & 1 else '<H', body, q)[0]
                    q += 4 if typ & 1 else 2
                    idx()
                    if seg == text: self.funcs[name] = off
            elif typ in (0xa0, 0xa1):
                seg = idx()
                off = struct.unpack_from('<I' if typ == 0xa1 else '<H', body, q)[0]
                q += 4 if typ == 0xa1 else 2
                data = body[q:]
                last = (seg, off)
                if seg == text:
                    self.code[off:off + len(data)] = data
            elif typ in (0xc2, 0xc3):
                flags = body[q]; attr = body[q + 1]; q += 3
                q += 4 if typ == 0xc3 else 2
                idx()                       # type index
                if attr & 0x0f == 0:        # explicit allocation: public base
                    grp = idx(); seg = idx()
                    if seg == 0: q += 2
                name = self.lnames[idx()]
                if flags & 1:               # continuation of the previous one
                    comdats[-1][1].extend(body[q:])
                else:
                    comdats.append((name, bytearray(body[q:]), set()))
                last = ('comdat', len(comdats[-1][1]) - len(body[q:]))
            elif typ in (0x9c, 0x9d):
                while q < len(body):
                    b = body[q]
                    if b & 0x80 == 0:      # THREAD subrecord
                        q += 1
                        method = (b >> 2) & 7
                        if method < 3: idx()
                        continue
                    loc = ((b << 8) | body[q + 1]) & 0x3ff
                    q += 2
                    fix = body[q]; q += 1
                    if not (fix & 0x80):
                        if ((fix >> 4) & 7) < 3: idx()
                    if not (fix & 0x08): idx()
                    if not (fix & 0x04):
                        q += 4 if typ == 0x9d else 2
                    if last and last[0] == text:
                        self.relocs.add(last[1] + loc)
                    elif last and last[0] == 'comdat':
                        comdats[-1][2].add(last[1] + loc)
        self.text_end = len(self.code)
        self.ends = {}
        for name, data, rel in comdats:
            off = (len(self.code) + 15) & ~15
            self.code.extend(bytes(off - len(self.code)))
            self.funcs[name] = off
            self.code.extend(data)
            self.ends[name] = len(self.code)
            self.relocs.update(off + r for r in rel)

    def ranges(self):
        """function name -> (start, end) using the next symbol as the end"""
        items = sorted(self.funcs.items(), key=lambda kv: kv[1])
        out = {}
        for i, (n, o) in enumerate(items):
            e = items[i + 1][1] if i + 1 < len(items) else len(self.code)
            if o < self.text_end: e = min(e, self.text_end)
            e = self.ends.get(n, e)
            out[n] = (o, e)
        return out
