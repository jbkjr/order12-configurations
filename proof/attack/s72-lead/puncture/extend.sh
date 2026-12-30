#!/bin/sh
set -eu
cd "$(dirname "$0")"
p=${NAUTY_PREFIX:-/opt/homebrew}
sh replay.sh
nice -n 18 build/enum 11 >build/upto11.txt
nice -n 18 uv run --offline --no-project python -B twentynine.py >build/29.log
cmp build/29.log ../../../verify/s72-deletion/twentynine.txt
nice -n 18 uv run --offline --no-project python -B switches.py >build/lifts.log
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -I"$p/include" iso.cpp -L"$p/lib" -lnauty -o build/iso
nice -n 18 build/iso <build/all.in >build/iso.txt
cmp build/iso.txt ../../../verify/s72-deletion/iso29.txt
awk 'NR==FNR {if ($3==1&&$1>9)x[$1]=1; next} $1 in x {$1="ex 127"; print}' build/iso.txt build/all.in >build/extra.in
test "$(wc -l <build/extra.in)" -eq 5
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 ../support/joint.cpp -o build/checkextras
nice -n 18 build/checkextras <build/extra.in >build/extra.log
cat build/lifts.log build/extra.log >build/lift29.txt
cmp build/lift29.txt ../../../verify/s72-deletion/lift29.txt
cat build/lift29.txt
