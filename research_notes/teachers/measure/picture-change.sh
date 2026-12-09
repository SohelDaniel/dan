#!/bin/bash
# How much of the time a video's picture is at rest, and how often it changes a lot: two frames a second, each
# compared with the one before (the mean brightness of their difference, at 160 x 90).
#   picture-change.sh NAME FILE...     prints: name, minutes, and the share of half-seconds at rest, with a small change, with a large one
name=$1; shift
for f in "$@"; do
  ffmpeg -nostdin -hide_banner -nostats -i "$f" -an -vf "fps=2,scale=160:90,format=gray,tblend=all_mode=difference,signalstats,metadata=print:key=lavfi.signalstats.YAVG:file=-" -f null - 2>/dev/null |
    awk -F= -v n="$name" '/YAVG/ { t++; if ($2 < 0.15) rest++; else if ($2 < 4) small++; else big++ }
      END { if (t) printf "%s\t%.1f\t%.0f\t%.0f\t%.0f\n", n, t/120, 100*rest/t, 100*small/t, 100*big/t }'
done
