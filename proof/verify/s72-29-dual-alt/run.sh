#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Wpedantic check.cpp -o build/check
nice -n 18 uv run --offline --no-project --no-cache python -B run.py
