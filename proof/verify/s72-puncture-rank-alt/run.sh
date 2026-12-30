#!/bin/sh
set -eu
cd "$(dirname "$0")"
binary=$(mktemp ./.check.XXXXXX)
trap 'rm -f "$binary"' EXIT
nice -n 18 c++ -std=c++20 -O3 -Wall -Wextra -Wpedantic -Werror check.cpp -o "$binary"
nice -n 18 "$binary" "$@"
