#!/bin/sh
set -eu
cd "$(dirname "$0")/orbits"
mkdir -p build
nice -n 19 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror pgl_mass.cpp -o build/pgl
gzip -dc upto15.txt.gz >build/masks
nice -n 19 build/pgl --self-test --check-unrefined 10 --k-max 14 build/masks
