#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
export PYTHONPATH=../../attack/s72-lead/puncture
nice -n 19 uv run --offline --no-project python -B generate.py >build/arcs
nice -n 19 uv run --offline --no-project python -B ten.py >build/census
cmp ten.txt build/census
nice -n 19 "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O3 arc.cpp -o build/arc
nice -n 19 "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O3 ten.cpp -o build/ten
nice -n 19 build/arc <build/arcs >build/all.log
cmp arcs.txt build/all.log
nice -n 19 build/ten <build/K28 >build/tentest
cmp grids.txt build/tentest
awk '{s+=$15}END{if(NR!=27||s!=2219760)exit 1;print NR,s}' build/all.log
tail -2 build/tentest
