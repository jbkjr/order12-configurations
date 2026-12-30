#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
(
nice -n 18 uv run --offline --no-project python -B geometry.py
nice -n 18 c++ -O3 -std=c++20 -Wall -Wextra -Werror split.cpp -o build/split
nice -n 18 build/split control <build/any.in
nice -n 18 build/split split <build/split.in
nice -n 18 uv run --offline --no-project python -B axis4.py
nice -n 18 c++ -O3 -std=c++20 -Wall -Wextra -Werror axis4.cpp -o build/axis4
nice -n 18 build/axis4 <build/t4.in >build/latest
tail -2 build/latest
) >build/run.log
cmp build/latest verdicts.txt
cmp build/run.log results.txt
nice -n 18 uv run --offline --no-project python -B ../s72-axis28-alt/check.py >build/census
cmp census.txt build/census
sh ../s72-axis28-alt/cover.sh
cmp ../s72-axis28-alt/build/verdicts ../s72-axis28-alt/verdicts.txt
nice -n 18 uv run --offline --no-project python -B compare.py >build/comparison
cmp comparisons.txt build/comparison
sh ../s72-axis28-independent/run.sh
cat build/run.log build/comparison
