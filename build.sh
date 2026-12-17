#!/usr/bin/env bash
set -eu
root=$(cd "$(dirname "$0")" && pwd)
build=${BUILD_DIR:-"$root/build"}
cmake -S "$root" -B "$build" "$@"
cmake --build "$build" --target check-pytablegen --parallel "${JOBS:-2}"
