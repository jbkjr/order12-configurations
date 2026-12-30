#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 uv run --offline --no-project python -B tables.py >build/census
cmp census.txt build/census
cmp jobs.txt build/jobs
nice -n 18 uv run --offline --no-project python -B witness.py >build/witness
cmp witness.txt build/witness
nice -n 18 uv run --offline --no-project python -B ../s72-centers28-alt/check.py >build/alt
cmp alt.txt build/alt
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror joint.cpp -o build/check
nice -n 18 build/check <build/inputs >build/first
cmp verdicts.txt build/first
sh ../s72-centers28-alt/cover.sh
cmp ../s72-centers28-alt/verdicts.txt ../s72-centers28-alt/build/verdicts
nice -n 18 uv run --offline --no-project python -B compare.py >build/summary
cmp results.txt build/summary
cat build/summary
