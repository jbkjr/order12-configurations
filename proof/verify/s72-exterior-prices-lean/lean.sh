#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
scratch=$(mktemp -d "${TMPDIR:-/tmp}/s72-exterior-prices-lean.XXXXXX")
trap 'rm -f "$scratch/Mm/ExteriorPrices/Challenge.olean"; rmdir "$scratch/Mm/ExteriorPrices" "$scratch/Mm" "$scratch"' EXIT
mkdir -p "$scratch/Mm/ExteriorPrices"

cd "$root/lean/mm"
export LEAN_NUM_THREADS=1
nice -n 18 lake env sh -eu -c '
    lean -j 1 -o "$1/Mm/ExteriorPrices/Challenge.olean" Mm/ExteriorPrices/Challenge.lean
    LEAN_PATH="$1:$LEAN_PATH" lean -j 1 Mm/ExteriorPrices/Main.lean
' sh "$scratch"
