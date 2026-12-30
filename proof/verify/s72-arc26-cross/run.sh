#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
cd ../s72-arc26-alt
sed -e 's/num_points=26/num_points=28/' -e 's/priority{4311759359,59391,4311759807}/priority{0,1,2}/' -e 's/count==500/count==6659/' -e 's/n==26/n==28/' check.cpp >../s72-arc26-cross/build/paired.cpp
cd ../s72-arc26-cross
nice -n 19 uv run --offline --no-project python -B audit.py inputs >build/cases
nice -n 19 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror build/paired.cpp -o build/check
nice -n 19 build/check <build/cases >build/paired.log
nice -n 19 uv run --offline --no-project python -B audit.py build/paired.log
