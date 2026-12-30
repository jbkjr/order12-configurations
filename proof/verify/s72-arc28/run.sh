#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 uv run --offline --no-project python -B space.py >build/lines
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror direct.cpp -o build/direct
nice -n 18 build/direct <build/lines >build/results
cmp results.txt build/results
cat build/results
nice -n 18 uv run --offline --no-project python -B alternate.py >build/second
cmp alt.txt build/second
cat build/second
