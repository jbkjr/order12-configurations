#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Wpedantic check.cpp -o build/check
(ulimit -t "${RULING_CPU_LIMIT:-880}"; exec nice -n 18 build/check "$@")
