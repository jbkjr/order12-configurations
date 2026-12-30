#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror ../s72-twoarc/stabilize.cpp -o build/stabilize
printf '137481169751\n26048737627\n137758794071\n' | nice -n 18 build/stabilize >build/stabilizers
nice -n 18 uv run --offline --no-project python -B prepare.py >build/required
cat build/required
(cd build && shasum -a 256 -c ../inputs.sha256)
