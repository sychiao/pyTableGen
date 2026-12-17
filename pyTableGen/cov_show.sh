#!/usr/bin/env bash
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
cmake --build "${BUILD_DIR:-$root/build/checks}" --target coverage-pytablegen
