#!/bin/bash
# Run the StopSim reference cases and summarise each output.
#
# Usage: run_tests.sh STOPSIM_BINARY OUTPUT_DIR [case ...]
#   STOPSIM_BINARY  StopSim executable (its Geant4 environment must already be
#                   set up, e.g. use the `stopsim` wrapper)
#   OUTPUT_DIR      where per-case run folders and <case>.txt summaries go
#   case            subset of cases/*.mac names (default: all of cases/*.mac);
#                   long cases in cases/long/ only run when named
# Environment: STOPSIM_THREADS=N runs every case on N threads (multithreaded
#   builds; default: StopSim's own, all hardware threads)
#
# Compare two summary folders with compare.py.
set -u
here="$(cd "$(dirname "$0")" && pwd)"
bin="$(realpath "$1")"; out="$(realpath -m "$2")"; shift 2
cases=("$@")
[ ${#cases[@]} -eq 0 ] && cases=($(cd "$here/cases" && ls *.mac | sed 's/\.mac$//'))

export STOPSIM_TESTDATA="$here/data"
mkdir -p "$out"
status=0
for c in "${cases[@]}"; do
  d="$out/$c"; rm -rf "$d"; mkdir -p "$d"
  echo "== $c"
  start=$(date +%s)
  mac="$here/cases/$c.mac"; [ -f "$mac" ] || mac="$here/cases/long/$c.mac"
  if [ ! -f "$mac" ]; then echo "   no such case"; status=1; continue; fi
  if [ -n "${STOPSIM_THREADS:-}" ]; then   # thread count must come before /run/initialize
    printf '/run/numberOfThreads %s\n/control/execute %s\n' "$STOPSIM_THREADS" "$mac" > "$d/threads.mac"
    mac="$d/threads.mac"
  fi
  (cd "$d" && "$bin" "$mac" > run.log 2>&1)
  rc=$?
  echo "   exit=$rc  time=$(( $(date +%s) - start ))s"
  if [ $rc -ne 0 ] || [ ! -f "$d/Stopmat.root" ]; then
    echo "   FAILED, see $d/run.log"; status=1; continue
  fi
  root -l -b -q "$here/summarise.C(\"$d/Stopmat.root\")" 2>/dev/null \
    | grep -E '^[a-z]+\.' > "$out/$c.txt"
  echo "   $(grep -c . "$out/$c.txt") quantities -> $out/$c.txt"
done
exit $status
