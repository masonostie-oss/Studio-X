#!/bin/sh
# The X line's float guard: simulation code never uses floating point, so every machine and the DSi compute the
# same numbers and replays match. Fails if the word float or double appears in the C files of the folders given.
#   kit/float-guard.sh core ow-core        (platform layers and tools may use floats: leave them out)
set -eu
[ $# -gt 0 ] || { echo "usage: float-guard.sh folder..." >&2; exit 2; }
found=0
for d in "$@"; do
    for f in "$d"/*.c "$d"/*.h; do
        [ -f "$f" ] || continue
        if grep -nwE 'float|double' "$f"; then found=1; echo "  ^ in $f" >&2; fi
    done
done
[ "$found" = 0 ] || { echo "float guard: floating point in simulation code" >&2; exit 1; }
echo "float guard: clean ($*)"
