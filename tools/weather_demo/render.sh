#!/usr/bin/env bash
# Build the isolated demo, check surface response and render the complete clip.
set -euo pipefail
cd "$(dirname "$0")"
test -f walker.bin || { echo 'Brak walker.bin. Zobacz README.md.' >&2; exit 1; }
g++ -std=c++17 -O2 testduo.cpp -o testduo
./testduo
g++ -std=c++17 -O3 -march=native -shared -fPIC ahead.cpp -o ahead.so
mkdir -p ahead
seq 0 3 | xargs -P4 -I% python3 ahead.py % 576 4
python3 dusk_audio.py
python3 mix_weather.py
bash make_duo.sh
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 Dzikie-Ziemie-Pogoda-i-Siersc.mp4)" = 576
