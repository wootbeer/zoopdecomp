#!/bin/sh
# Compile one source file and compare it with the original.
# usage: tools/build.sh src/FILE.c [function...] [-v]
#
# The game was compiled as C++ by
# WATCOM C/C++ 10.0a: wpp386 -5r -s -oxat -zp4. The sources here are plain C
# that also compiles as C++, so the port can stay C.
#
# With $WATCOM10 set to a WATCOM 10.0a install (the directory holding binb\
# and h\; see decomp/README.md), the file is compiled as C++ by the real
# compiler under DOSBox, which gives the byte match. Otherwise Open Watcom 2.0
# in $WATCOM (default /opt/ow) compiles it, which gets close but not exact.
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
src=$1; shift
exe=${ZOOP_EXE:-$here/GLOAD.EXE}
base=$(basename "${src%.*}")
obj=$here/build/$base.obj
mkdir -p "$here/build"
if [ -n "$WATCOM10" ]; then
	# DOS wants 8.3 names: zoop_data.c -> ZOOPDATA.CPP
	dos=$(echo "$base" | tr -d _ | cut -c1-8 | tr a-z A-Z)
	work=$(mktemp -d "$here/build/w10.XXXXXX")
	trap 'rm -rf "$work"' EXIT
	cp "$here/src/zoop.h" "$work/ZOOP.H"
	cp "$src" "$work/$dos.CPP"
	# 10.0a needs more than DOSBox's default 16 MB, or DOS/4GW swaps and a build takes minutes
	printf '[dosbox]\nmemsize=63\n[cpu]\ncore=dynamic\ncycles=max\n' > "$work/dosbox.conf"
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 300 dosbox -noconsole -conf "$work/dosbox.conf" \
		-c "mount c $WATCOM10" -c "mount d $work" \
		-c "set PATH=C:\\BINB;C:\\BIN" -c "set INCLUDE=C:\\H;D:\\" -c "set WATCOM=C:\\" \
		-c "set DOS4G=QUIET" -c "d:" \
		-c "wpp386 ${WFLAGS:--bt=dos -5r -s -oxat -zp4} $dos.CPP > OUT.TXT" -c "exit" > /dev/null 2>&1
	tr -d '\r' < "$work/OUT.TXT" | grep -v '^WATCOM\|^Copyright' || true
	[ -f "$work/$dos.OBJ" ] || exit 1
	cp "$work/$dos.OBJ" "$obj"
else
	export WATCOM=${WATCOM:-/opt/ow}
	export PATH=$WATCOM/binl64:$WATCOM/binl:$PATH
	export INCLUDE=$here/src:$WATCOM/h
	wpp386 -q -bt=dos -5r -s -oxat -zp4 -fo="$obj" "$src"
fi
python3 "$here/tools/match.py" "$exe" "$obj" "$@"
