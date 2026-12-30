#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
p=${NAUTY_PREFIX:-/opt/homebrew}
a=../../attack/s72-lead/puncture
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror -I"$p/include" "$a/subsets.cpp" -L"$p/lib" -lnauty -o build/enumerate
(ulimit -t "${STAGE_CPU_SECONDS:-55}"; nice -n 18 build/enumerate 14 >build/upto14.txt)
PYTHONPATH="$a" nice -n 18 uv run --offline --no-project python -B make.py >build/census.txt
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror -I"$p/include" compare.cpp -L"$p/lib" -lnauty -o build/compare
awk 'NF!=$3+3{exit 1} {$2=28;print}' build/for26.in >build/ordered.in
nice -n 18 build/compare <build/ordered.in >build/maps.txt 2>build/reps.in
wc -l build/reps.in
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror joint.cpp -o build/joint
(ulimit -t "${STAGE_CPU_SECONDS:-400}"; nice -n 18 build/joint <build/reps.in >build/verdicts.txt)
tail -2 build/verdicts.txt

for f in census.txt maps.txt verdicts.txt; do cmp "$f" "build/$f"; done
nice -n 18 uv run --offline --no-project python -B dual.py >build/dual.txt
cmp dual.txt build/dual.txt
