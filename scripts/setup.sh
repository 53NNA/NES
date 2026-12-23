#!/bin/bash
# Run once after cloning. Git does not turn on a repo's hooks by itself.
set -euo pipefail
cd "$(dirname "$0")/.."

scripts/find-clang-format.sh >/dev/null
git config core.hooksPath .githooks
echo "Done. C++ files will be formatted each time you commit."
