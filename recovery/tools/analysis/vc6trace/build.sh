#!/bin/sh
# build.sh <scratch-dir> <lane>: make <scratch>/vc6t, a traced copy of the VC6 toolchain
# (BIN copied, C2.DLL renamed C2REAL.DLL, the proxy built by VC6 itself in its place).
# ~/.cache/opensmacx/toolchain/vc6 is only read.
set -e
S=$1; LANE=$2
[ -n "$S" ] && [ -n "$LANE" ] || { echo 'build.sh: usage: build.sh <scratch-dir> <lane> (your own lane; no default)' >&2; exit 2; }
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../.." && pwd)
MAIN=${OPENSMACX_MAIN:-/home/fran6co/code/OpenSMACX}
VC6=${VC6_ROOT:-$HOME/.cache/opensmacx/toolchain/vc6}
export VC6_PREFIX=$MAIN/.opensmacx/wine/worker-$LANE
mkdir -p "$S/vc6t" "$S/proxy"
if [ ! -f "$S/vc6t/BIN/C2REAL.DLL" ]; then
  cp -r "$VC6/BIN" "$S/vc6t/BIN"
  mv "$S/vc6t/BIN/C2.DLL" "$S/vc6t/BIN/C2REAL.DLL"
  for d in INCLUDE LIB CRT ATL MFC; do ln -sfn "$VC6/$d" "$S/vc6t/$d"; done
fi
cp "$HERE/c2proxy.c" "$HERE/c2proxy.def" "$S/proxy/"
cd "$S/proxy"
VC6_ROOT=$VC6 "$ROOT/cmake/toolchain/vc6-cl" /nologo /c /O1 /W3 /Foc2proxy.obj c2proxy.c
VC6_ROOT=$VC6 "$ROOT/cmake/toolchain/vc6-link" /nologo /DLL /NODEFAULTLIB /ENTRY:DllMain /DEF:c2proxy.def /OUT:C2.DLL c2proxy.obj kernel32.lib user32.lib
cp C2.DLL "$S/vc6t/BIN/C2.DLL"
echo "built $S/vc6t/BIN/C2.DLL"
