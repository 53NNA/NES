#!/bin/bash
# Measures how fast the emulator plays the games in roms/, and compares the result
# with the original version in benchmarks/baseline.txt.
#
#   scripts/benchmark.sh                  everything (a few minutes)
#   scripts/benchmark.sh --runs 1         a quick look
#   scripts/benchmark.sh --only smb       one game
#   scripts/benchmark.sh --lto            build like android/build.sh does
#   scripts/benchmark.sh --save FILE      keep the results
#
# Times from another computer cannot be compared with yours. To make your own
# baseline, check out the commit that added this file and use
# --save benchmarks/baseline.txt there.
set -euo pipefail
cd "$(dirname "$0")/.."

flags=(-c opt)
baseline=benchmarks/baseline.txt
if [ "${1:-}" = "--lto" ]; then
    shift
    flags+=(--copt=-O3 --copt=-flto --linkopt=-O3 --linkopt=-flto)
    baseline=benchmarks/baseline-lto.txt
fi

bazel build "${flags[@]}" //benchmarks:benchmark
compare=()
if [ -f "$baseline" ]; then
    compare=(--compare "$baseline")
fi
bazel-bin/benchmarks/benchmark benchmarks/games roms ${compare[@]+"${compare[@]}"} "$@"
