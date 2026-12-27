#!/bin/bash
set -eu
dest="${1:-../Optional/Compact}"
mkdir -p "$dest"
ffmpeg -y -loglevel error -f rawvideo -pixel_format rgba -video_size 3936x3936 -i atlas.rgba -vf scale=1968:1968:flags=area -frames:v 1 -c:v png -compression_level 7 -pred sub -threads 2 "$dest/Foundry-RGBA.png"
