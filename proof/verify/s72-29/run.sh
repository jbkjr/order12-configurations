#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
p=attack/s72-lead/puncture
v=verify/s72-29
b="$p/build"
mkdir -p "$b"
sh "$p/extend.sh" >"$b/extend.run"
echo '29-point census, component flips, identifications and extra exclusions matched'
sh verify/s72-eleven-alt/run.sh >"$b/eleven.run"
cmp verify/s72-eleven-alt/replay.txt "$b/eleven.run"
echo 'Independent eleven-deletion census matched'
nice -n 18 "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror "$v/orient.cpp" -o "$b/orient"
nice -n 18 "$b/orient" "$b/all.in" >"$b/orient.run"
cmp "$v/orient.txt" "$b/orient.run"
echo 'Balanced assignments and five independent exclusions matched'
nice -n 18 uv run --offline --no-project python -B "$p/exterior.py" "$b/29.log" >"$b/primary29.run"
cmp "$v/primary.txt" "$b/primary29.run"
echo 'Primary price proof matched'
sh verify/s72-29-dual-alt/run.sh >"$b/alternate29.run"
cmp verify/s72-29-dual-alt/replay.txt "$b/alternate29.run"
echo 'Separate price proof and negative controls matched'
if test "${CHECK_LEAN:-1}" = 1; then
    sh verify/s72-exterior-prices-lean/lean.sh >"$b/lean29.run"
    cmp verify/s72-exterior-prices-lean/axioms.txt "$b/lean29.run"
    cat "$b/lean29.run"
fi
echo '29-point checks passed'
