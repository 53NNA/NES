#!/bin/bash
# Plays the games in roms/ with two versions of the emulator and checks that every
# frame is the same: picture, sound, registers, cycles, memory and PPU.
#
#   scripts/compare-replays.sh <commit> [frames]
#
# <commit> is the version to compare the current files with. It needs the
# benchmarks folder, so it cannot be older than the commit that added it.
set -euo pipefail
cd "$(dirname "$0")/.."

if [ $# -lt 1 ]; then
    echo "usage: scripts/compare-replays.sh <commit> [frames]" >&2
    exit 2
fi
commit="$1"
frames="${2:-4000}"

scratch="$(mktemp -d "${TMPDIR:-/tmp}/nes-replay.XXXXXXXX")"
trap 'rm -rf "$scratch"' EXIT
git archive --prefix=old/ "$commit" | tar -x -C "$scratch"

bazel build -c opt //benchmarks:replay
cp bazel-bin/benchmarks/replay "$scratch/new-replay"
(cd "$scratch/old" && bazel build -c opt //benchmarks:replay)
cp "$scratch/old/bazel-bin/benchmarks/replay" "$scratch/old-replay"
(cd "$scratch/old" && bazel shutdown)

# compare <name> <scenario> <options>: plays both versions and looks for a difference.
compare() {
    local name="$1" scenario="$2"
    shift 2
    "$scratch/old-replay" "$scenario" roms "$frames" "$@" >"$scratch/$name.old" &
    local old=$!
    "$scratch/new-replay" "$scenario" roms "$frames" "$@" >"$scratch/$name.new"
    wait "$old"
    if cmp -s "$scratch/$name.old" "$scratch/$name.new"; then
        echo "same:      $name ($frames frames)"
    else
        echo "DIFFERENT: $name, first in:"
        diff "$scratch/$name.old" "$scratch/$name.new" | head -4 || true
        return 1
    fi
}

failed=0
for scenario in benchmarks/games/*.txt; do
    rom="$(sed -n 's/^rom //p' "$scenario")"
    game="$(basename "$scenario" .txt)"
    if [ ! -f "roms/$rom" ]; then
        echo "skipped:   $game, there is no roms/$rom"
        continue
    fi
    compare "$game" "$scenario" || failed=1
    compare "$game-step" "$scenario" --step || failed=1
    compare "$game-random" "$scenario" --random 1 || failed=1
done
exit "$failed"
