#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
for asset in base.in primary-reference.txt; do
    if ! test -f "build/$asset"; then
        gzip -dc "fixtures/$asset.gz" >"build/$asset"
    fi
done
shasum -a 256 -c inputs.sha256
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
nice -n 19 uv run --offline --no-project --no-cache python -B prepare.py
nice -n 19 "${CXX:-c++}" -O3 -std=c++20 -Wall -Wextra -Werror check.cpp -o build/check
(ulimit -t "${STAGE_CPU_SECONDS:-4885}"; exec nice -n 19 build/check <build/cases.in)
