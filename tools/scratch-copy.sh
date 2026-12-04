#!/bin/zsh
# A copy of the working tree to build and test in, so the ./tutor here is never relinked while the tutor runs it.
#   tools/scratch-copy.sh DIR     copy what git tracks (and new files it does not ignore) to DIR, link the node
#                                 modules and the voice key into it, and build ./tutor there
# Every test finds the binary beside itself, so `make -C DIR test check golden append` then tests the copy.
set -e
REPO=${0:A:h:h}
BOX=${1:?usage: tools/scratch-copy.sh DIR}
mkdir -p "$BOX"
(cd "$REPO" && git ls-files -co --exclude-standard -z) | rsync -a --from0 --files-from=- "$REPO/" "$BOX/"
for d in tools/tex tools/notes chat/mcp; do
  [[ -d "$REPO/$d/node_modules" && ! -e "$BOX/$d/node_modules" ]] && ln -s "$REPO/$d/node_modules" "$BOX/$d/node_modules"
done
[[ -f "$REPO/.inworld_key" && ! -e "$BOX/.inworld_key" ]] && ln -s "$REPO/.inworld_key" "$BOX/.inworld_key"
make -C "$BOX" -s tutor
echo "scratch copy: built $BOX/tutor"
