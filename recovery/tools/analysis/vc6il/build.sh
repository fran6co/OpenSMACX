#!/bin/sh
# build.sh <scratch-dir> [lane]: build <scratch>/ilkeep.dll, the pass-through back end that keeps the
# front end's IL files (see ilkeep.c). Built by VC6 itself; ~/.cache/opensmacx/toolchain/vc6 is only read.
set -e
S=$1; LANE=${2:-20}
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../.." && pwd)
MAIN=${OPENSMACX_MAIN:-/home/fran6co/code/OpenSMACX}
export VC6_PREFIX=$MAIN/.opensmacx/wine/worker-$LANE
mkdir -p "$S/ilkeep"
cp "$HERE/ilkeep.c" "$HERE/ilkeep.def" "$S/ilkeep/"
cd "$S/ilkeep"
"$ROOT/cmake/toolchain/vc6-cl" /nologo /c /O1 /W3 /Foilkeep.obj ilkeep.c
"$ROOT/cmake/toolchain/vc6-link" /nologo /DLL /NODEFAULTLIB /ENTRY:DllMain /DEF:ilkeep.def /OUT:ilkeep.dll ilkeep.obj kernel32.lib user32.lib
echo "built $S/ilkeep/ilkeep.dll"
