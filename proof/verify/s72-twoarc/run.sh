#!/bin/sh
set -eu
cd "$(dirname "$0")"
sh generate.sh
nice -n 18 "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O3 joint.cpp -o build/joint
for x in 8598335319 413282587;do
    nice -n 18 build/joint <build/$x.in >build/$x.log
    cmp $x.txt build/$x.log
    tail -1 build/$x.log
done
sh ../s72-twoarc-alt/run.sh >build/second.out
cmp ../s72-twoarc-alt/replay.txt build/second.out
nice -n 18 uv run --offline --no-project python -B facts.py audit >build/report
cmp results.txt build/report
cat build/report
