#!/bin/sh
# Re-render the hero: static layers, the 18 s loop for landscape, ultrawide and portrait, the posters and the stills.
# Needs gcc with OpenMP, ffmpeg with libx264, and Python 3 with Pillow. Takes about 35 minutes on two cores.
set -e
cd "$(dirname "$0")"
gcc -O3 -march=native -ffast-math -fopenmp hexfield2.c -o hexfield2 -lm
OUT=../../assets/bg
WORK=${WORK:-/tmp/hexfield}
mkdir -p "$WORK/wide" "$WORK/ultra" "$WORK/tall"
#                     W    H    SPP yaw pitch dist fov hx   hy
./hexfield2 static 2560 1440 9   20  50    19   32  0.66 0.43 "$WORK/wide"    # landscape screens up to 2.1:1
./hexfield2 static 3440 1434 9   20  50    19   30  0.64 0.44 "$WORK/ultra"   # wider than 2.1:1 (ultrawide monitors)
./hexfield2 static 1080 1920 9   20  56    21   46  0.64 0.27 "$WORK/tall"    # portrait, 4:5 and narrower
for o in wide:2560x1440 ultra:3440x1434 tall:1080x1920; do
  n=${o%%:*}; s=${o#*:}
  ./hexfield2 frames "$WORK/$n" 24 0 432 | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s "$s" -r 24 -i - \
    -c:v libx264 -preset slow -crf 18 -profile:v high -pix_fmt yuv420p -x264-params aq-mode=3:aq-strength=0.9:deblock=-1,-1 \
    -movflags +faststart -an "$OUT/hero-$n.mp4"
  ./hexfield2 frames "$WORK/$n" 24 0 1 "$WORK/$n/poster.ppm"   # first frame: the hero flush, emblem glowing
  ./hexfield2 frames "$WORK/$n" 24 9 1 "$WORK/$n/still.ppm"    # 9 s: the hero risen
  python3 -c "from PIL import Image; [Image.open('$WORK/$n/%s.ppm' % k).save('$OUT/%s-$n.webp' % k, quality=90, method=6) for k in ('poster', 'still')]"
done
