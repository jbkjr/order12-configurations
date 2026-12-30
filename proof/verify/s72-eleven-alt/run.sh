#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build=$(mktemp -d "${TMPDIR:-/tmp}/s72-eleven-build.XXXXXX")
trap 'rm -f "$build/check"; rmdir "$build"' EXIT HUP INT TERM
cd "$root"
nice -n 18 c++ -O3 -std=c++20 -Wall -Wextra -pedantic -Werror check.cpp -o "$build/check"
nice -n 18 "$build/check"
