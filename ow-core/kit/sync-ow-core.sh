#!/bin/sh
# Refreshes a game's pinned copy of ow-core from a Studio-X checkout. Copy this file to the game's tools/ folder:
#   tools/sync-ow-core.sh ../Studio-X
# Then run the game's `make test`: its check numbers must not change. If one does, ow-core changed the bytes an
# existing function makes, which ow-core never does on purpose: keep the old copy and report it.
set -eu
src="${1:?usage: tools/sync-ow-core.sh /path/to/Studio-X}/ow-core"
[ -f "$src/ow.h" ] || { echo "no ow-core in $src" >&2; exit 1; }
here="$(cd "$(dirname "$0")/.." && pwd)"
rm -rf "$here/ow-core.new"
mkdir "$here/ow-core.new"
(cd "$src" && tar cf - --exclude=build --exclude=PINNED .) | (cd "$here/ow-core.new" && tar xf -)
rm -rf "$here/ow-core"
mv "$here/ow-core.new" "$here/ow-core"
name="$(basename "$(cd "$src/.." && pwd)")"
commit="$(git -C "$src/.." rev-parse --short HEAD 2>/dev/null || echo unknown)"
printf 'Copied from %s %s on %s\n' "$name" "$commit" "$(date -u +%Y-%m-%d)" > "$here/ow-core/PINNED"
echo "ow-core now matches $name $commit; run make test"
