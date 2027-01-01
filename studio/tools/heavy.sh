#!/bin/sh
# Plays a game's heavy scenes on the stand-in DSi and says which DSi limit it passes, in which scene, and what grew:
#   tools/heavy.sh game checkout [base]
# game is a folder in games/, checkout the game's own repo, and base a commit or branch of it to compare with.
#   studio/tools/heavy.sh voxel_x ../voxel-x origin/main
# Needs a 32-bit gcc (gcc-multilib). Each game's own GitHub checks run this on every push. Gives 0: fine, else not.
set -e
[ $# -ge 2 ] || { sed -n '2,6p' "$0"; exit 1; }
game=$1 src=$(cd "$2" && pwd) base=$3
cd "$(dirname "$0")/.."
B=build/heavy/$game
rm -rf "$B" build/host/new build/host/old     # never parts of the last version looked at
mkdir -p "$B"
tell() {                                      # kind, text
    echo "$2"
    if [ -n "$GITHUB_ACTIONS" ]; then echo "::$1 title=Heavy scenes::$2"; fi
}
library() { make -s -j"$(nproc)" -f lib.mk TARGET=host GAME="$game" SRC="$1" OUT="$B/$2.so"; }

make -s build/heavy_scenes
if ! library "$src" new; then
    tell error "Studio X can't build this version, so the DSi check did not run. Does games/$game need a change to match? Put it on a Studio-X branch with the same name as this one."
    exit 1
fi
if [ -n "$base" ]; then
    # a checkout on GitHub holds one commit only, so the other one may have to be fetched
    if at=$(git -C "$src" rev-parse -q --verify "$base^{commit}"); then :
    elif [ "$(git -C "$src" rev-parse --is-shallow-repository)" = true ] && git -C "$src" fetch -q --depth 1 origin "$base"; then
        at=$(git -C "$src" rev-parse FETCH_HEAD)
    fi
    if [ -n "$at" ]; then
        mkdir "$B/before"
        git -C "$src" archive "$at" | tar -x -C "$B/before"
        library "$B/before" old || { tell warning "Studio X can't build the version before, so only the limits are checked."; rm -f "$B/old.so"; }
    else tell warning "No version to compare with ($base), so only the limits are checked."
    fi
fi
build/heavy_scenes "$B"
