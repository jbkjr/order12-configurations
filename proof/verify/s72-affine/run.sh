#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror check.cpp -o build/check
nice -n 18 build/check >build/verified
cmp results.txt build/verified
cat build/verified
