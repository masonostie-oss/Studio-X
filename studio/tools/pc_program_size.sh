#!/bin/sh
# A rough size, in bytes, of a game's DSi program from its PC objects, for a build without the real one.
#   pc_program_size.sh size-tool object...
# For Voxel X 1.1 the real DSi program (3,496,484 bytes, with its libraries) was 0.92 of its PC objects.
tool=$1
shift
"$tool" "$@" | awk 'NR > 1 { sum += $4 } END { print int(sum * 0.92) }'
