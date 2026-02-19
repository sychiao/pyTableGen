set -euo pipefail

LLVM_COV_BIN="${LLVM_COV_BIN:-$(command -v llvm-cov || xcrun --find llvm-cov)}"

"$LLVM_COV_BIN" report \
  src/tablegen/binding.cpython-*.so \
  -instr-profile=cov_data/cov.profdata \
  -ignore-filename-regex='(.*/lib/Demangle/ItaniumDemangle.cpp)|
                          |(.*/lib/TableGen/Error.cpp)|
                          |(.*/lib/TableGen/TG.*)|
                          |(.*/include/llvm/Demangle/.*)|
                          |(.*/include/llvm/Support/.*)|
                          |(.*/include/llvm/ADT/.*)|
                          |(.*/lib/Support/.*)|
                          |(.*/include/llvm/Config/.*)'
