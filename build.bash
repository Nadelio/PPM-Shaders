#!/usr/bin/env bash
set -euo pipefail

image_format=${1:-PPM}
image_format=${image_format^^}

color_format=${2:-RGB}
color_format=${color_format^^}

mkdir -p build
clang -Iinclude -Ivendor src/main.c src/vector.c vendor/flags.c -o build/main.exe
./build/main.exe --image "$image_format" --color "$color_format"

if ! command -v ffmpeg >/dev/null 2>&1; then
    echo "ffmpeg is required to generate video_output.mp4" >&2
    exit 1
fi

ffmpeg -y -i "output\\frame-%02d.${image_format,,}" -r 60 "output\\video_output.mp4"
echo "Generated video from frames"

if rm -f -- output/*.ppm output/*.pam output/*.pgm output/*.pbm; then
    echo "Cleaned up temporary image files"
else
    echo "Some temporary image files could not be removed" >&2
fi