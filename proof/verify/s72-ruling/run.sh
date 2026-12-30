#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 uv run --offline --no-project python -B geometry.py >build/prep.log
cmp prep.txt build/prep.log
nice -n 18 "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O3 direct.cpp -o build/proof
nice -n 18 build/proof <build/full.in >build/proof.log
cmp verdicts.txt build/proof.log
nice -n 18 uv run --offline --no-project python -B audit.py build/proof.log
cat build/prep.log build/proof.log
