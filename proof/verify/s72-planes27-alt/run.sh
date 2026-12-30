#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
d=../s72-planes27/build
nice -n 19 uv run --offline --no-project python -B input.py >build/input.log
cmp input.txt build/input.log
nice -n 19 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror solve.cpp -o build/arc
nice -n 19 build/arc <"$d/arcs" >build/paired.log
nice -n 19 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror -DSUBPLANE solve.cpp -o build/ten
nice -n 19 build/ten <"$d/K28" >build/grid.log
nice -n 19 uv run --offline --no-project python -B check.py
