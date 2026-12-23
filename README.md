# NES emulator

An NES emulator in plain C++17, written to learn how a CPU and the hardware
around it work.

## Setup (macOS)

```sh
xcode-select --install     # compiler and clang-format, if you don't have them
brew install bazelisk      # provides the `bazel` command
scripts/setup.sh           # turns on formatting at commit time (once per clone)
```

## Everyday commands

| Command | What it does |
|---|---|
| `bazel test //...` | Build everything and run all the tests |
| `scripts/format.sh` | Format all C++ files |
| `scripts/format.sh --check` | Report badly formatted files without changing them |

C++ files are formatted automatically when you commit. GitHub Actions checks the
formatting and runs the tests on every pull request.
