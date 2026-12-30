#!/bin/sh
set -eu
cd "$(dirname "$0")"
test -f build/grid30.txt
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 ../support/joint.cpp -o build/alternate
awk 'NF!=128||$1!=NR-1 {exit 1} {$1="ex 127";print} END{if(NR!=8)exit 1}' build/grid30.txt >build/alternate.in
nice -n 18 build/alternate <build/alternate.in >build/alternate.log
cat build/alternate.log
