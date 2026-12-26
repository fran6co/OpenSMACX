#!/bin/sh
# run.sh <scratch> <script.cfg> <cl arguments...>: compile through the traced toolchain copy on lane VC6TRACE_LANE (required:
# no default lane, each worker traces on its own lane).
# The script's `log` line may be omitted: `log <script minus .cfg>.log` is prepended when absent.
S=$1; CFG=$2; shift 2
[ -n "$VC6TRACE_LANE" ] || { echo 'run.sh: set VC6TRACE_LANE to your own lane' >&2; exit 2; }
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../../../.." && pwd)
MAIN=${OPENSMACX_MAIN:-/home/fran6co/code/OpenSMACX}
w() { printf 'Z:%s' "$(printf '%s' "$1" | tr / '\\')"; }
case "$CFG" in /*) ;; *) CFG=$PWD/$CFG ;; esac
if ! grep -q '^log ' "$CFG"; then { printf 'log %s\n' "$(w "${CFG%.cfg}.log")"; cat "$CFG"; } > "$CFG.run"; else cp "$CFG" "$CFG.run"; fi
VC6TRACE="$(w "$CFG.run")" VC6_ROOT=$S/vc6t VC6_INCLUDE=${VC6_INCLUDE:-$HOME/.cache/opensmacx/toolchain/vc6/INCLUDE} VC6_LIB=${VC6_LIB:-$HOME/.cache/opensmacx/toolchain/vc6/LIB} \
  VC6_PREFIX=$MAIN/.opensmacx/wine/worker-$VC6TRACE_LANE exec "$ROOT/cmake/toolchain/vc6-cl" "$@"
