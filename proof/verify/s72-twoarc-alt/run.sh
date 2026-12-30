#!/bin/sh
set -eu
cd "$(dirname "$0")"
data="${1:-../s72-twoarc/build/test29all.in}"
if [ ! -f "$data" ]; then
    echo "Missing 330-table input. Run sh verify/s72-twoarc/generate.sh from the repository root." >&2
    exit 1
fi
mkdir -p build
nice -n 18 uv run --offline --no-project --no-cache -- "${CXX:-c++}" \
    -O3 -Wall -Wextra -Wpedantic -std=c++20 check.cpp -o build/check
shasum -a 256 "$data"
nice -n 18 build/check < "$data"
