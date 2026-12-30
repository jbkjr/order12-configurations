#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
p=${NAUTY_PREFIX:-/opt/homebrew}
a=../../attack/s72-lead/puncture
export PYTHONPATH="$a"
nice -n 19 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror -I"$p/include" "$a/subsets.cpp" -L"$p/lib" -lnauty -o build/enumerate
nice -n 19 build/enumerate 13 >build/upto13.txt
runpy(){ nice -n 19 uv run --offline --no-project python -B "$@"; }
runpy make.py >build/census
runpy profile.py >build/count
runpy positive.py >build/positive
runpy ungrid.py >build/gridstats
runpy twogrid.py >build/2g
runpy witness.py >build/2w
runpy verify.py >build/verified
cmp residual.txt build/verified
cmp witnesses.txt build/2w
runpy jointpos.py >build/jointpos
cmp tangencies.txt build/jointpos
awk 'NF!=$3+3{exit 1} {$1=NR-1;$2=29;print}' build/for27.in >build/alltables
nice -n 19 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror paired.cpp -o build/paired
nice -n 19 build/paired 4000000 <build/alltables >build/allout
sed 's/ cpu .*//' build/allout >build/paired-records
cmp paired.txt build/paired-records
nice -n 19 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror grid.cpp -o build/grid
nice -n 19 build/grid <build/in27 >build/out27
cmp grids.txt build/out27
runpy results.py
cat build/verified
