#!/bin/bash
# Usage:
#   scripts/format.sh           format every C++ file in the repo
#   scripts/format.sh --check   change nothing; fail if a file needs formatting
set -euo pipefail
cd "$(dirname "$0")/.."

clang_format=$(scripts/find-clang-format.sh)

if [ "${1:-}" = "--check" ]; then
    args=(--dry-run --Werror)
elif [ $# -eq 0 ]; then
    args=(-i)
else
    echo "usage: scripts/format.sh [--check]" >&2
    exit 2
fi

# Tracked files plus new files that are not ignored.
git ls-files -z --cached --others --exclude-standard -- '*.h' '*.cpp' |
    xargs -0 sh -c '[ $# -eq 0 ] || "$0" "$@"' "$clang_format" "${args[@]}" --
