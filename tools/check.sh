#!/usr/bin/env bash
# Pass LLVM_DIR for a standalone build. Tests run only against the built module.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
build=${BUILD_DIR:-"$root/build/checks"}
cmake -S "$root" -B "$build" -G Ninja \
    -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DPYTABLEGEN_SANITIZERS=ON -DPYTABLEGEN_COVERAGE=ON "$@"
cmake --build "$build" --parallel "${JOBS:-2}" --target format-pytablegen
cmake --build "$build" --parallel "${JOBS:-2}" --target coverage-pytablegen
cmake --build "$build" --parallel "${JOBS:-2}" --target tidy-pytablegen
