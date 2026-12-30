#!/bin/sh
set -eu
root=$(CDPATH='' cd -- "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
mkdir -p "$scratch/Mm/CapTen"
export LEAN_NUM_THREADS=1
cd "$root/lean/mm"
nice -n 18 lake env lean -o "$scratch/Mm/CapTen/Challenge.olean" Mm/CapTen/Challenge.lean
nice -n 18 lake env sh -c '
    export LEAN_PATH="$1${LEAN_PATH:+:$LEAN_PATH}"
    exec lean "$2"
' sh "$scratch" Mm/CapTen/Main.lean
