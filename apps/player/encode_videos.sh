#!/bin/zsh
# encode bg2..bg4 one at a time, no rgb intermediate 
cd "${WORK:-.}"   # work folder with hgv_enc, assemble.py and the mask files
V=${VIDEOS:-./videos}
enc() {
  ffmpeg -v error -y -i $2 -loop 1 -i mask${3}.pgm -filter_complex "[0]scale=w=${3}:h=${4}:flags=lanczos,format=gbrp[v];[1]format=gbrp[m];[v][m]blend=all_mode=multiply:shortest=1,format=rgb24,split[a][b];[a]palettegen=max_colors=256:stats_mode=full[p];[b][p]paletteuse=dither=bayer:bayer_scale=4" -f rawvideo -pix_fmt pal8 ${1}.pal8 || return 1
  python3 assemble.py ${3} ${4} ${1}.pal8 ${1}.raw && rm -f ${1}.pal8 && ./hgv_enc ${1}.raw ${1}.hgv 900 ${5}
}
enc player_bg4 $V/bg4_city_17s.mp4 400 240 half && ./hgv_test_half player_bg4.raw player_bg4.hgv 100 bg4.ppm && rm -f player_bg4.raw
enc player_bg2 $V/bg2_night_drive_10s.mp4 800 480 && ./hgv_test player_bg2.raw player_bg2.hgv 60 bg2.ppm && rm -f player_bg2.raw
enc player_bg3 $V/bg3_windmills_12s.mp4 800 480 && ./hgv_test player_bg3.raw player_bg3.hgv 72 bg3.ppm && rm -f player_bg3.raw
ls -la *.hgv > done.txt 2>&1; df -h / >> done.txt
echo ALLDONE
