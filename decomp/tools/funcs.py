"""Find the functions in the code object by following calls from the entry
point and from every fixup that points into code.

usage: python funcs.py GLOAD.EXE > funcs.txt
Prints: start end callers-count first-string-referenced
"""
import sys, struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM
sys.path.insert(0, __import__('os').path.dirname(__file__))
from le import LE

def analyse(path):
    le = LE(path)
    code = le.objects[0]
    cb, ce = code['base'], code['base'] + code['vsize']
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    entry = le.objects[le.eip_obj - 1]['base'] + le.eip
    starts = {entry: 0}
    # every fixup target into code is a possible function (or jump table entry)
    for a, t in le.fixups.items():
        if cb <= t < ce:
            starts.setdefault(t, 0)
    seen_insn = {}
    work = list(starts)
    funcs = {}
    calls = {}
    tables = {}
    jumptargets = set()
    tablesites = set()
    while work:
        f = work.pop()
        if f in funcs: continue
        todo, body = [f], set()
        while todo:
            a = todo.pop()
            if a in body or not (cb <= a < ce): continue
            while cb <= a < ce and a not in body:
                ins = next(md.disasm(le.read(a, 16), a), None)
                if ins is None: break
                body.add(a)
                seen_insn[a] = ins
                m = ins.mnemonic
                if m == 'call' and ins.operands[0].type == X86_OP_IMM:
                    t = ins.operands[0].imm
                    calls.setdefault(t, set()).add(f)
                    if t not in funcs: work.append(t)
                if m.startswith('j') and ins.operands[0].type == X86_OP_IMM:
                    todo.append(ins.operands[0].imm)
                if m == 'jmp' and ins.operands[0].type == X86_OP_MEM and ins.operands[0].mem.scale == 4:
                    # switch: jmp [reg*4 + table], the table is a run of fixups
                    t = None
                    for k in range(ins.size):
                        if a + k in le.fixups: t = le.fixups[a + k]
                    if t is not None:
                        tables[t] = f
                        while t in le.fixups and cb <= le.fixups[t] < ce:
                            case = le.fixups[t]
                            todo.append(case); jumptargets.add(case); tablesites.add(t)
                            t += 4
                if m in ('ret', 'retf', 'iretd', 'jmp', 'hlt'):
                    break
                a += ins.size
        funcs[f] = body
    # drop "functions" that are only switch cases of another function
    for t in jumptargets:
        if t in funcs and t not in calls and not any(t in b for g, b in funcs.items() if g != t):
            pass
    inside = set()
    for g, b in funcs.items():
        for x in b:
            if x != g: inside.add(x)
    for t in list(funcs):
        if t in inside and t not in calls and t != entry:
            del funcs[t]
    le.tablesites = tablesites
    return le, funcs, calls

if __name__ == '__main__':
    le, funcs, calls = analyse(sys.argv[1])
    for f in sorted(funcs):
        b = funcs[f]
        if not b: continue
        print('%08x %08x %3d' % (f, max(b), len(calls.get(f, ()))))
