#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
p=${NAUTY_PREFIX:-/opt/homebrew}
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror -I"$p/include" subsets.cpp -L"$p/lib" -lnauty -o build/enum
nice -n 18 build/enum 10 >build/upto10.txt
nice -n 18 uv run --offline --no-project python -B small.py build/upto10.txt >build/small.txt
cat build/small.txt
