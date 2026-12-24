#!/bin/sh
# A rough size, in bytes, of a game's DSi program from its PC objects, for a build without the real one.
#   pc_program_size.sh size-tool object...
# Fixed data is the same size on both (32-bit). The DSi's code comes out at about 0.6 of the PC's, and the libraries
# add about 128 KB.
tool=$1
shift
"$tool" "$@" | awk 'NR > 1 { code += $1; data += $2 + $3 } END { print int(code * 0.6) + data + 131072 }'
