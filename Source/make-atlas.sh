#!/bin/bash
set -eu
dest="${1:-kit/LuaUI/Foundry}"
mkdir -p "$dest"
g++ -O3 -std=c++17 pack.cpp -o pack
./pack
for fmt in rgb rgba; do
    pix=rgba
    if [ "$fmt" = rgb ]; then pix=rgb24; fi
    ffmpeg -y -loglevel error -f rawvideo -pixel_format "$pix" -video_size 3936x3936 -i "atlas.$fmt" -frames:v 1 -c:v png -compression_level 7 -pred sub -threads 2 "$dest/Foundry-${fmt^^}.png"
done
