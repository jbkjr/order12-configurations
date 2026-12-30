#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
nice -n 18 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror -pedantic check.cpp -o build/check
exec nice -n 18 build/check "$@"
