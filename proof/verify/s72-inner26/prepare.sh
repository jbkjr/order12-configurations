#!/bin/sh
# Rebuild every input using only the audited census. Write to a separate
# directory so this command cannot overwrite an active sweep.
set -eu
cd "$(dirname "$0")"
root=$PWD
out=${1:-"$root/build/fresh"}
mkdir -p "$out"
mkdir "$out/build"
awk '$1=="no" && $2=="pair" {print $3}' ../s72-26/census.txt >"$out/build/keys26"
test "$(wc -l <"$out/build/keys26")" -eq 13
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror ../s72-twoarc/stabilize.cpp -o "$out/build/stabilize"
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror generate.cpp -o "$out/build/generate"
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror solve.cpp -o "$out/build/solve"
cd "$out"
nice -n 18 build/stabilize <build/keys26 >build/stabilizers
nice -n 18 uv run --offline --no-project python -B "$root/seed.py"
while read -r x; do
    nice -n 18 build/generate <"build/$x.raw" >"build/$x.in"
done <build/keys26 2>build/stats
cmp "$root/stats.txt" build/stats
shasum -a 256 -c "$root/inputs.sha256"
cat build/stats
