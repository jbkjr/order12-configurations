#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$root/verify/s72-grid-lean/build"
scratch=$(mktemp -d "$root/verify/s72-grid-lean/build/check.XXXXXX")
mkdir -p "$scratch/Mm/GridCenters"
cd "$root/lean/mm"
export LEAN_NUM_THREADS=1
nice -n 19 lake env sh -eu -c '
  lean -j 1 -o "$1/Mm/GridCenters/Challenge.olean" Mm/GridCenters/Challenge.lean
  LEAN_PATH="$1:$LEAN_PATH" lean -j 1 Mm/GridCenters/Main.lean
' sh "$scratch"
