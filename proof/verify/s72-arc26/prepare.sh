#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
p=${NAUTY_PREFIX:-/opt/homebrew}
a=../../attack/s72-lead/puncture
export PYTHONPATH="$a"
nice -n 19 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror -I"$p/include" "$a/subsets.cpp" -L"$p/lib" -lnauty -o build/census-driver
nice -n 19 build/census-driver 14 >build/upto14.txt
nice -n 19 uv run --offline --no-project python -B make.py >build/census
nice -n 19 uv run --offline --no-project python -B base.py
awk 'NF!=$3+3{exit 1} {$1=NR-1;$2=28;print}' build/Kpair.in >build/expanded
nice -n 19 uv run --offline --no-project python -B dual.py
shasum -a 256 -c decks.sha256
