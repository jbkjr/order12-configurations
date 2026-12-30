#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
sed -e 's/constexpr int point_count = 29;/constexpr int point_count = 30;/' -e 's/if (fewest <= 1)/if (pivot >= 0 \&\& fewest <= 1)/' ../s72-twoarc-alt/check.cpp >build/deck.cpp
nice -n 18 "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O3 covers.cpp -o build/covers
nice -n 18 build/covers <../s72-centers28/build/inputs >build/verdicts
tail -2 build/verdicts
