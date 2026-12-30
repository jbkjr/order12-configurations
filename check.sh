#!/bin/sh
set -eu
cd "$(dirname "$0")"
shasum -a 256 -c SHA256SUMS
sh orbits.sh
nice -n 19 uv run --offline --no-project python -B coordinates.py
nice -n 19 uv run --offline --no-project python -B whole-plane/replay.py "${1:-records}"
