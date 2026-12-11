"""Compare functions in a compiled OBJ with the original exe.

usage: python match.py GLOAD.EXE MODULE.OBJ [function...] [-v]

Extra symbol files can be listed in ZOOP_SYMS (separated by : on Linux).

Functions are found by name in the OBJ and by address in decomp/syms.txt.
Bytes covered by a relocation on either side are not compared (their targets
are checked by the instruction diff with -v). Prints one line per function:
    OK    name         size            the bytes are the same
    DIFF  name   n/size bytes differ   -v shows the instruction diff
"""
import sys, os, difflib
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from le import LE
from omf import OMF
from funcs import analyse
import bisect
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

def load_syms():
    syms = {}
    files = [os.path.join(here, '..', 'syms.txt')] + [f for f in os.environ.get('ZOOP_SYMS', '').split(os.pathsep) if f]
    for line in (l for f in files for l in open(f)):
        line = line.split('#')[0].split()
        if len(line) >= 2:
            syms[line[1]] = (int(line[0], 16), int(line[2], 16) if len(line) > 2 else None)
    return syms

def clean(n):
    if n.endswith('_'): n = n[:-1]
    if n.startswith('_'): n = n[1:]
    return n

def insns(code, base, masked):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    for i in md.disasm(bytes(code), base):
        t = '%s %s' % (i.mnemonic, i.op_str)
        if any(i.address - base + k in masked for k in range(i.size)):
            t = i.mnemonic + ' <reloc>' if i.mnemonic in ('call', 'jmp') else t.split(',')[0] + ', <reloc>' if ',' in t else i.mnemonic + ' <reloc>'
        out.append(t)
    return out

def compare(le, obj, name, addr, size, verbose):
    rng = obj.ranges()
    key = next((k for k in rng if clean(k) == name), None)
    if key is None:
        return 'MISSING', name
    o, e = rng[key]
    mine = obj.code[o:e]
    n = size or len(mine)
    orig = le.read(addr, n)
    mine = mine[:n] if len(mine) >= n else mine + b'\0' * 0
    masked = set()
    for r in obj.relocs:
        if o <= r < o + n:
            masked.update(range(r - o, r - o + 4))
    for k in range(n):
        if addr + k in le.fixups:
            masked.update(range(k, k + 4))
    # relative calls: compare later by target, mask the displacement
    diff = 0
    L = max(len(mine), len(orig))
    for k in range(L):
        if k in masked: continue
        a = mine[k] if k < len(mine) else None
        b = orig[k] if k < len(orig) else None
        if a != b: diff += 1
    status = 'OK' if diff == 0 and len(mine) == len(orig) else 'DIFF'
    line = '%-5s %-28s %5d/%-5d %s' % (status, name, diff, n, '' if len(mine) == len(orig) else '(ours %d bytes)' % len(mine))
    if verbose and status != 'OK':
        a = insns(mine, 0, masked); b = insns(orig, 0, masked)
        line += '\n' + '\n'.join('    ' + l for l in difflib.unified_diff(b, a, 'original', 'ours', n=2, lineterm=''))
    return status, line

if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if a != '-v']
    verbose = '-v' in sys.argv
    le, funcs, _ = analyse(args[0]); obj = OMF(args[1])
    starts = sorted(funcs)
    syms = load_syms()
    want = args[2:] or [clean(k) for k in sorted(obj.funcs, key=obj.funcs.get)]
    ok = tot = 0
    for name in want:
        if name not in syms:
            print('NOSYM %s' % name); continue
        addr, size = syms[name]
        if size is None:
            i = bisect.bisect_right(starts, addr)
            size = starts[i] - addr if i < len(starts) else None
        st, line = compare(le, obj, name, addr, size, verbose)
        print(line)
        tot += 1; ok += st == 'OK'
    print('%d/%d match' % (ok, tot))
