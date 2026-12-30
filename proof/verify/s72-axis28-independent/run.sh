#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 uv run --offline --no-project --no-cache python -B geometry.py
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror cover.cpp -o build/cover
nice -n 18 build/cover <build/rows.in
