set -euo pipefail

mkdir -p cov_data

LLVM_PROFDATA_BIN="${LLVM_PROFDATA_BIN:-$(command -v llvm-profdata || xcrun --find llvm-profdata)}"
UV_CACHE_DIR="${UV_CACHE_DIR:-.uv-cache}"

LLVM_PROFILE_FILE="cov_data/cov.profraw" UV_CACHE_DIR="$UV_CACHE_DIR" uv run --extra dev pytest
"$LLVM_PROFDATA_BIN" merge -sparse cov_data/cov.profraw -o cov_data/cov.profdata

echo "Show Coverage of Binding part"
sh cov_show.sh
