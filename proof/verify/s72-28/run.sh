#!/bin/sh
set -eu
cd "$(dirname "$0")/../../attack/s72-lead/puncture"
v=../../../verify/s72-28
mkdir -p build
p=${NAUTY_PREFIX:-/opt/homebrew}
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror -I"$p/include" subsets.cpp -L"$p/lib" -lnauty -o build/enum
nice -n 18 build/enum 12 >build/upto12.txt
nice -n 18 uv run --offline --no-project python -B simultaneous.py >build/simultaneous.txt
cmp "$v/simultaneous.txt" build/simultaneous.txt
nice -n 18 uv run --offline --no-project python -B positive.py >build/positive.txt
cmp "$v/positive.txt" build/positive.txt
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror -I"$p/include" compare.cpp -L"$p/lib" -lnauty -o build/compare
nice -n 18 build/compare <build/simultaneous.in >build/compare.txt 2>build/reps.in
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror triple.cpp -o build/triple
nice -n 18 build/triple <build/reps.in >build/first28.log
nice -n 18 uv run --offline --no-project python -B "$v/join.py" >build/results28.txt
cmp "$v/results.txt" build/results28.txt
cat build/results28.txt
nice -n 18 uv run --offline --no-project python -B "$v/dual.py" build/positive.txt >build/dual28.txt
cmp "$v/dual.txt" build/dual28.txt
nice -n 18 uv run --offline --no-project python -B "$v/../s72-tangent-alt/check.py" build/simultaneous.txt >build/tangent28.txt
cmp "$v/../s72-tangent-alt/replay.txt" build/tangent28.txt
echo "Three dual-arc criteria and the independent tangent test matched"
