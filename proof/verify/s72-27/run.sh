#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
p=${NAUTY_PREFIX:-/opt/homebrew}
a=../../attack/s72-lead/puncture
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror -I"$p/include" "$a/subsets.cpp" -L"$p/lib" -lnauty -o build/enumerate
nice -n 18 build/enumerate 13 >build/upto13.txt
PYTHONPATH="$a" nice -n 18 uv run --offline --no-project python -B make.py >build/census.txt
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror -I"$p/include" compare.cpp -L"$p/lib" -lnauty -o build/compare
awk 'NF!=$3+3{exit 1} {$2=29;print}' build/for27.in >build/ordered.in
nice -n 18 build/compare <build/ordered.in >build/maps.txt 2>build/reps.in
wc -l build/reps.in
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror joint.cpp -o build/joint
nice -n 18 build/joint <build/reps.in >build/verdicts.txt
tail -1 build/verdicts.txt
cmp census.txt build/census.txt
cmp verdicts.txt build/verdicts.txt
cmp maps.txt build/maps.txt
sh prepare.sh
cmp required.txt build/required
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror insert.cpp -o build/insert
for x in 137481169751 26048737627 137758794071;do
    nice -n 18 build/insert <build/$x.in >build/$x.log
    cmp "$x.txt" "build/$x.log"
    tail -1 build/$x.log
done
sh ../s72-27-alt/run.sh >build/other.out
nice -n 18 uv run --offline --no-project python -B check.py build/other.out
