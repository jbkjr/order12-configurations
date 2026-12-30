#!/bin/sh
set -eu
cd "$(dirname "$0")"
data="${1:-../s72-inner26/build}"
mkdir -p build
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
nice -n 18 uv run --offline --no-project --no-cache python -B pins.py "$data"
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror check.cpp -o build/check
ulimit -t "${STAGE_CPU_SECONDS:-280}"
nice -n 18 build/check "$data" ../s72-inner26/stats.txt
