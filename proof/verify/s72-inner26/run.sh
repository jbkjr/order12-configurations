#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
d=$(mktemp -d "$PWD/build/new-run.XXXXXX")
printf 'Fresh directory %s\n' "$d"
nice -n 18 uv run --offline --no-project python -B controls.py
sh prepare.sh "$d"
nice -n 18 uv run --offline --no-project python -B finish.py --fresh "$d/build" >"$d/final11.txt"
cmp final11.txt "$d/final11.txt"
cat "$d/final11.txt"
