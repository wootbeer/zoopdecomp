#!/bin/sh
# Compile one source file with Open Watcom and compare it with the original.
# usage: tools/build.sh src/FILE.C [function...] [-v]
#
# Uses $WATCOM10 (Watcom C/C++ 10.0, for the byte match) if set, otherwise
# Open Watcom 2.0 in $WATCOM (default /opt/ow), which gets close but not exact.
# Flags: register calling (-3r), no stack checks (-s), full optimisation,
# natural structure alignment (-zp4: LEVEL, TUPDATE and SPRITE have holes).
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
src=$1; shift
exe=${ZOOP_EXE:-$here/GLOAD.EXE}
obj=$here/build/$(basename "${src%.*}").obj
mkdir -p "$here/build"
if [ -n "$WATCOM10" ]; then
	echo "Watcom 10.0 runs under DOSBox, not wired up yet" >&2; exit 1
fi
export WATCOM=${WATCOM:-/opt/ow}
export PATH=$WATCOM/binl64:$WATCOM/binl:$PATH
export INCLUDE=$here/src:$WATCOM/h
wcc386 -q -bt=dos -3r -s -oxat -zp4 -fo="$obj" "$src"
python3 "$here/tools/match.py" "$exe" "$obj" "$@"
