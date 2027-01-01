#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
c++ -std=c++17 -O3 tools/gallery.cpp -o build/gallery-clip
build/gallery-clip "$1" | ffmpeg -v error -y -f rawvideo -pixel_format rgb565le -s 418x418 -r 50 -i pipe:0 -vf pad=466:466:24:24:black -pix_fmt yuv420p -crf 14 -preset fast -movflags +faststart "scene-$1.mp4"
