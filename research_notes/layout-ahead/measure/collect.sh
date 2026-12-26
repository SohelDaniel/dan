#!/bin/bash
# Play every lesson in a folder through a measuring build of the engine and keep what it writes down.
#   collect.sh ENGINE_DIR LESSONS_DIR OUT_DIR [JOBS]
# ENGINE_DIR: a scratch copy of the repository (tools/scratch-copy.sh) with measure.patch applied to main.cpp and
# built. LESSONS_DIR: one script a lesson, group-name.dan (a chat's turns joined in order). Then: count.py OUT_DIR
set -u
engine=$(cd "$1" && pwd); lessons=$(cd "$2" && pwd); mkdir -p "$3"; out=$(cd "$3" && pwd); jobs=${4:-4}
cd "$engine" || exit 1
ls "$lessons"/*.dan | while read -r f; do basename "$f" .dan; done |
  xargs -P "$jobs" -I{} sh -c 'TUTOR_MEASURE="$1/$3.m" ./tutor "$2/$3.dan" --layout-report "$1/$3.json" 2>"$1/$3.err" || echo "failed: $3"' sh "$out" "$lessons" {}
echo "lessons: $(ls "$lessons"/*.dan | wc -l | tr -d " "), reports: $(ls "$out"/*.json 2>/dev/null | wc -l | tr -d " ")"
