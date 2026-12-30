#!/bin/sh
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
cd "$here/../../lean/mm"
export LEAN_NUM_THREADS=1
scratch=$(mktemp -d "$here/.lean.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
mkdir -p "$scratch/Mm/PairCenters"
nice -n 18 lake env sh -eu -c '
    lean -j 1 -o "$1/Mm/PairCenters/Challenge.olean" Mm/PairCenters/Challenge.lean
    LEAN_PATH="$1:$LEAN_PATH" lean -j 1 Mm/PairCenters/Main.lean
' sh "$scratch"
