#!/bin/sh
set -eu
cd "$(dirname "$0")"
export CHECK_LEAN="${CHECK_LEAN:-0}"
case "${1:-spot}" in
  independent-audit|independent)
    (cd verify/s72-arc26; sh prepare.sh)
    if test "$1" = independent; then
      sh verify/s72-arc26-alt/run.sh >independent-500.txt
      nice -n 19 uv run --offline --no-project python -B verify/s72-arc26-alt/audit.py independent-500.txt
      sh verify/s72-arc26-cross/run.sh
    else
      nice -n 19 uv run --offline --no-project python -B verify/s72-arc26-alt/audit.py
      gzip -dc verify/s72-arc26-cross/paired.txt.gz >paired6659.txt
      nice -n 19 uv run --offline --no-project python -B verify/s72-arc26-cross/audit.py paired6659.txt
    fi
    exit 0 ;;
  arc26-audit|arc26)
    (cd verify/s72-arc26
    sh prepare.sh
    nice -n 19 uv run --offline --no-project python -B seal.py audit
    if test "$1" = arc26; then nice -n 19 uv run --offline --no-project python -B seal.py replay; fi)
    exit 0 ;;
  arc) sh verify/s72-planes27/run.sh; sh verify/s72-planes27-alt/run.sh; exit 0 ;;
  input)
    (cd verify/s72-planes27
     mkdir -p build
     export PYTHONPATH=../../attack/s72-lead/puncture
     nice -n 19 uv run --offline --no-project python -B generate.py >build/arcs
     nice -n 19 uv run --offline --no-project python -B ten.py >build/census
     cmp ten.txt build/census)
    (cd verify/s72-planes27-alt
     nice -n 19 uv run --offline --no-project python -B input.py >audit.txt
     cmp input.txt audit.txt
     mkdir -p build
     cp arcs.txt build/paired.log
     cp grids.txt build/grid.log
     nice -n 19 uv run --offline --no-project python -B check.py)
    exit 0 ;;
  extra)
    (cd verify/s72-unrestricted27; PYTHONPATH=../../attack/s72-lead/puncture nice -n 19 uv run --offline --no-project python -B three.py >fresh.txt; cmp three.txt fresh.txt)
    nice -n 19 uv run --offline --no-project python -B verify/s72-unrestricted27-alt/three.py >new3.txt
    cmp verify/s72-unrestricted27-alt/three.txt new3.txt
    nice -n 19 uv run --offline --no-project python -B verify/s72-26-final-alt/sealed.py
    if test "${CHECK_LEAN:-1}" = 1; then sh verify/s72-grid-lean/run.sh; fi
    echo Extra-checks-passed
    exit 0 ;;
  paired) if ! test -s verify/s72-unrestricted27/build/alltables || ! test -s verify/s72-unrestricted27/build/in27; then sh check.sh near; fi; sh verify/s72-unrestricted27-alt/run.sh; exit 0 ;;
  near) sh verify/s72-unrestricted27/run.sh; exit 0 ;;
  last) sh verify/s72-axis28/run.sh; sh verify/s72-ruling/run.sh; sh verify/s72-ruling-alt/run.sh --raw; echo Both-final-cases-passed; exit 0 ;;
  grids) sh verify/s72-centers28/run.sh; exit 0 ;;
  full) mode=replay ;;
  final) mode=replay ;;
  spot) mode=spot ;;
  *) echo 'usage: sh check.sh [independent-audit|independent|arc26-audit|arc26|arc|input|extra|paired|last|near|spot|grids|final|full]' >&2; exit 2 ;;
esac
if test "${1:-spot}" = full; then
sh verify/s72-affine/run.sh
sh verify/s72-affine-alt/verify.sh >alternative-affine.txt
cmp verify/s72-affine-alt/replay.txt alternative-affine.txt
echo affine-passed
v=verify/s72-deletion
sh attack/s72-lead/puncture/replay.sh
cmp "$v/primary.txt" attack/s72-lead/puncture/build/small.txt
sh verify/s72-puncture-rank-alt/run.sh --repeated >rank-report
cmp verify/s72-puncture-rank-alt/repeated-output.txt rank-report
echo "rank census passed"
if test "${CHECK_LEAN:-1}" = 1; then
for group in capten paircenters; do
    sh "verify/s72-$group-lean/lean.sh" >"$group.report"
    cmp "verify/s72-$group-lean/axioms.txt" "$group.report"
    cat "$group.report"
done
else echo "Lean checks skipped by request"; fi
nice -n 18 uv run --offline --no-project python -B verify/s72-cap10-alt/check.py >alt-report
cmp verify/s72-cap10-alt/results.txt alt-report
echo "cap arithmetic passed"
for case in replay swaps; do
    if [ "$case" = replay ]; then
       uv run --offline --no-project --no-cache python -B verify/s72-two30/replay.py >"$case.run"
    else
       uv run --offline --no-project --no-cache python -B verify/s72-two30/replay.py swaps >"$case.run"
    fi
    grep -v '^Elapsed ' "$case.run" >observed
    grep -v '^Elapsed ' "verify/s72-two30/$case.txt" >expected
    cmp observed expected
    echo "$case matched"
done
sh attack/s72-lead/puncture/cross.sh
cmp attack/s72-lead/puncture/build/alternate.log "$v/alternate.txt"
echo '30-point checks passed.'

sh verify/s72-29/run.sh
sh verify/s72-28/run.sh
sh verify/s72-arc28/run.sh
sh verify/s72-twoarc/run.sh
sh verify/s72-27/run.sh
echo Earlier-stages-passed

sh verify/s72-26/switches.sh
sh verify/s72-inner26/run.sh
sh verify/s72-centers28/run.sh
sh verify/s72-axis28/run.sh
sh verify/s72-ruling/run.sh
sh verify/s72-ruling-alt/run.sh --raw
sh verify/s72-unrestricted27/run.sh
sh check.sh paired
sh check.sh extra
sh check.sh arc
sh check.sh arc26
sh check.sh independent
fi
mkdir -p verify/s72-joint26/build
d=$(mktemp -d "$PWD/verify/s72-joint26/build/fresh.XXXXXX")
sh verify/s72-inner26/prepare.sh "$d"
sh verify/s72-26-coverage/run.sh "$d/build"
nice -n 18 uv run --offline --no-project python -B verify/s72-menu26/check.py "$d/build"
nice -n 18 uv run --offline --no-project python -B verify/s72-joint26/replay.py "$mode" "$d/build" "$d/verified"
echo Passed "${1:-spot}" mode
