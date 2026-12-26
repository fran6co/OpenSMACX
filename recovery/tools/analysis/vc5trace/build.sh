#!/bin/sh
# build.sh <scratch-dir> [lane]: make <scratch>/vc5t, a traced copy of the VC5 toolchain
# (BIN copied, C2.EXE renamed C2REAL.EXE, the launcher c5launch put in its place as C2.EXE,
# C5TRACE.DLL beside it; both built by VC6). The source folder is only read.
set -e
S=$1; LANE=${2:-9}
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../.." && pwd)
MAIN=${OPENSMACX_MAIN:-/home/fran6co/code/OpenSMACX}
VC5=${VC5_SRC:-$HOME/.cache/opensmacx/toolchain/vc5sp3}
VC6=${VC6_ROOT:-$HOME/.cache/opensmacx/toolchain/vc6}
export VC6_PREFIX=$MAIN/.opensmacx/wine/worker-$LANE
mkdir -p "$S/vc5t" "$S/c5build"
if [ ! -f "$S/vc5t/BIN/C2REAL.EXE" ]; then
  # -L: VC5_SRC's BIN may be a link; without it the link itself is copied and the
  # rename below would rename the real C2.EXE (round 30)
  cp -rL "$VC5/BIN" "$S/vc5t/BIN"
  chmod u+w "$S/vc5t/BIN"/*
  mv "$S/vc5t/BIN/C2.EXE" "$S/vc5t/BIN/C2REAL.EXE"
fi
cp "$HERE/c5launch.c" "$HERE/c5trace.c" "$S/c5build/"
cd "$S/c5build"
VC6_ROOT=$VC6 "$ROOT/cmake/toolchain/vc6-cl" /nologo /c /O1 /W3 /Gs999999 /Foc5launch.obj c5launch.c
VC6_ROOT=$VC6 "$ROOT/cmake/toolchain/vc6-link" /nologo /NODEFAULTLIB /ENTRY:start /SUBSYSTEM:CONSOLE /OUT:C2.EXE c5launch.obj kernel32.lib
VC6_ROOT=$VC6 "$ROOT/cmake/toolchain/vc6-cl" /nologo /c /O1 /W3 /Foc5trace.obj c5trace.c
VC6_ROOT=$VC6 "$ROOT/cmake/toolchain/vc6-link" /nologo /DLL /NODEFAULTLIB /ENTRY:DllMain /OUT:C5TRACE.DLL c5trace.obj kernel32.lib user32.lib
cp C2.EXE C5TRACE.DLL "$S/vc5t/BIN/"
echo "built $S/vc5t/BIN/C2.EXE and C5TRACE.DLL"
