#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror stabilize.cpp -o build/stabilize
printf '8598335319\n413282587\n' | nice -n 18 build/stabilize >build/maps
nice -n 18 uv run --offline --no-project python -B generate.py >build/prep.out
cmp prep.txt build/prep.out
cat build/prep.out
(cd build && shasum -a 256 -c ../inputs.sha256)
