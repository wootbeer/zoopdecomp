# Unpacks parts of WATCOM C/C++ 10.0 from the CD into a directory tree.
# usage: install.py CDDIR DESTDIR [dirnum...]
# CDDIR is the CD (or its ISO, extracted). Without dirnums it unpacks what
# tools/build.sh needs: bin, binb, h, h\sys, lib386, lib386\dos.
import sys, os, subprocess, tempfile
cd, dest = sys.argv[1], sys.argv[2]
want = set(int(x) for x in sys.argv[3:]) or {2, 3, 10, 12, 18, 19}
here = os.path.dirname(os.path.abspath(__file__))
wunpack = os.path.join(here, 'wunpack')
if not os.path.exists(wunpack):
    subprocess.run(['cc', '-O2', '-o', wunpack, os.path.join(here, 'wunpack.c'), os.path.join(here, 'wqsort.c')], check=True)
inf = open(os.path.join(cd, 'SETUP.INF'), encoding='latin-1').read().splitlines()
dirs = {}; files = []; sect = None
for l in inf:
    l = l.strip()
    if l.startswith('['): sect = l; continue
    if sect == '[Dirs]' and '=' in l:
        k, v = l.split('=', 1); parts = [x.strip() for x in v.split(',')]
        dirs[int(k)] = parts[0]
    if sect == '[Files]' and l.count(',') >= 5:
        f = [x.strip() for x in l.split(',')]
        files.append((f[0], f[1], int(f[3])))
# group split packs: "x.1" followed by "+x.2"...
jobs = []
for name, pack, d in files:
    if d not in want: continue
    if pack.startswith('+'): jobs[-1][1].append(pack[1:]); continue
    jobs.append((d, [pack]))
cdfiles = {f.upper(): f for f in os.listdir(cd)}
# the packs' Huffman tables were built with the 1994 CLIB qsort, whose order
# for equal keys differs from Open Watcom's: sortemu.py runs the one in NTSETUP.EXE
setup = os.path.join(cd, cdfiles['NTSETUP.EXE'])
env = dict(os.environ, WSORTCMD='%s %s/sortemu.py %s < wsort.in' % (sys.executable, here, setup))
tmp = tempfile.mkdtemp()
for d, packs in jobs:
    out = os.path.join(dest, dirs[d].replace('\\', '/'))
    os.makedirs(out, exist_ok=True)
    paths = [os.path.join(cd, cdfiles[p.upper()]) for p in packs]
    r = subprocess.run([wunpack, out] + paths, env=env, cwd=tmp,
                       capture_output=True, text=True)
    if r.returncode: print('FAIL', packs, r.stderr.strip()); continue
    for line in r.stdout.split('\n'):
        if line: print(dirs[d] + '\\' + line)
