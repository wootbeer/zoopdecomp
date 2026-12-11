# Sorted code order for a WATCOM 10 install pack, using the qsort in
# NTSETUP.EXE (0x427863) under unicorn. Usage: sortemu.py NTSETUP.EXE pack > order
import sys, struct
from unicorn import *
from unicorn.x86_const import *
# input on stdin: "symbol length" per line, in table order
exe=open(sys.argv[1],'rb').read()
L={}; idx=[]
for line in sys.stdin:
    s_,l_=map(int,line.split()); L[s_]=l_; idx.append(s_)
mu=Uc(UC_ARCH_X86, UC_MODE_32)
mu.mem_map(0x400000, 0x100000)
mu.mem_write(0x410000, exe[0x400:0x1ae00])          # BEGTEXT
mu.mem_write(0x430000, exe[0x1ae00:0x1dc00])        # DGROUP data
LEN=0x44081c; IND=0x44032c
lenarr=bytearray(320)
for s,l in L.items(): lenarr[s]=l
mu.mem_write(LEN, bytes(lenarr))
mu.mem_write(IND, struct.pack('<%di'%len(idx), *idx))
# flat memory: drop the segment register pushes and pops in qsort and its swap helper
import capstone
_md=capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_q=bytes(mu.mem_read(0x42783d, 0x427a37-0x42783d))
for _ins in _md.disasm(_q, 0x42783d):
    if _ins.mnemonic in ('push','pop') and _ins.op_str in ('es','ds','gs','fs'):
        mu.mem_write(_ins.address, b'\x90'*_ins.size)
mu.mem_map(0x7f0000, 0x10000); sp=0x7ff000
RET=0x7f0100; mu.mem_write(RET, b'\xf4')            # hlt
sp-=4; mu.mem_write(sp, struct.pack('<I', RET))
mu.reg_write(UC_X86_REG_ESP, sp)
mu.reg_write(UC_X86_REG_EAX, IND); mu.reg_write(UC_X86_REG_EDX, len(idx))
mu.reg_write(UC_X86_REG_EBX, 4); mu.reg_write(UC_X86_REG_ECX, 0x410f58)
def bad(uc, access, addr, size, value, ud):
    print("bad mem", hex(addr), "at", hex(uc.reg_read(UC_X86_REG_EIP)), file=sys.stderr); return False
mu.hook_add(UC_HOOK_MEM_INVALID, bad)
mu.emu_start(0x427863, RET, count=50_000_000)
out=struct.unpack('<%di'%len(idx), mu.mem_read(IND, 4*len(idx)))
assert all(L[out[i]]<=L[out[i+1]] for i in range(len(out)-1)), 'not sorted'
print('\n'.join(map(str,out)))
