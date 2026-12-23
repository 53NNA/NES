#!/bin/bash
# Prints the path of clang-format. On a Mac it ships with Apple's command line
# tools but is not on the PATH, so ask xcrun where it is.
if command -v clang-format; then
    exit 0
fi
if command -v xcrun >/dev/null && xcrun --find clang-format 2>/dev/null; then
    exit 0
fi
echo "clang-format not found. On a Mac, run: xcode-select --install" >&2
exit 1
