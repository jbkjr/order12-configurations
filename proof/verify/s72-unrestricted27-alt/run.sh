#!/bin/sh
set -eu
cd "$(dirname "$0")"
s=../s72-unrestricted27
test -s "$s/build/in27"
test -s "$s/build/alltables"
mkdir -p build
nice -n 19 "${CXX:-c++}" -O3 -Wall -Wextra -Werror -std=c++20 solve.cpp -o build/solve
nice -n 19 build/solve paired 1409 <"$s/build/alltables" >build/paired.log
nice -n 19 build/solve grids 124 <"$s/build/in27" >build/grid.log
nice -n 19 uv run --offline --no-project python -B check.py
