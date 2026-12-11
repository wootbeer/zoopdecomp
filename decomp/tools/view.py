"""Disassemble functions of the original exe.

usage: python view.py GLOAD.EXE ADDR [ADDR...]     (hex addresses, function starts)
       python view.py GLOAD.EXE --grep TEXT        functions whose listing contains TEXT
Fixup targets are shown as [=xxxxxxxx], strings as "...". Names from syms.txt
(next to this script's folder: decomp/syms.txt, "addr name" per line) are used.
"""
import sys, os
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from le import LE
from funcs import analyse

def load_syms():
    p = os.path.join(here, '..', 'syms.txt')
    syms = {}
    if os.path.exists(p):
        for line in open(p):
            line = line.split('#')[0].split()
            if len(line) >= 2: syms[int(line[0], 16)] = line[1]
    return syms

def string_at(le, t):
    o = le.obj_at(t)
    if not o: return None
    b = o['data'][t - o['base']:t - o['base'] + 60]
    e = b.find(0)
    if e < 2: return None
    s = b[:e]
    if all(32 <= c < 127 for c in s): return s.decode()

def listing(le, funcs, f, syms):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    body = sorted(funcs[f])
    out = []
    for a in body:
        ins = next(md.disasm(le.read(a, 16), a))
        txt = '%s %s' % (ins.mnemonic, ins.op_str)
        notes = []
        for k in range(ins.size):
            if a + k in le.fixups:
                t = le.fixups[a + k]
                n = syms.get(t)
                s = string_at(le, t)
                notes.append(n or ('"%s"' % s if s else '=%08x' % t))
        if ins.mnemonic == 'call' and ins.op_str.startswith('0x'):
            t = int(ins.op_str, 16); notes.append(syms.get(t, 'sub_%x' % t))
        out.append('%08x  %-24s %-40s %s' % (a, ins.bytes.hex(), txt, ' '.join(notes)))
    return out

if __name__ == '__main__':
    le, funcs, calls = analyse(sys.argv[1])
    syms = load_syms()
    if sys.argv[2] == '--grep':
        for f in sorted(funcs):
            L = listing(le, funcs, f, syms)
            if any(sys.argv[3] in l for l in L):
                print('== %08x %s' % (f, syms.get(f, ''))); print('\n'.join(L))
    else:
        for a in sys.argv[2:]:
            f = int(a, 16)
            print('== %08x %s' % (f, syms.get(f, ''))); print('\n'.join(listing(le, funcs, f, syms)))
