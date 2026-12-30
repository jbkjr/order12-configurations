#!/bin/sh
set -eu
cd "$(dirname "$0")"
data="${1:-../s72-27/build/test28forced.in}"
if [ ! -f "$data" ]; then
    echo "Missing input. Run sh verify/s72-27/prepare.sh from the repository root." >&2
    exit 1
fi
mkdir -p build
nice -n 18 uv run --offline --no-project --no-cache -- "${CXX:-c++}" \
    -O3 -Wall -Wextra -Wpedantic -std=c++20 check.cpp -o build/check
shasum -a 256 "$data"
ulimit -t "${STAGE_CPU_SECONDS:-285}"
nice -n 18 build/check < "$data"
