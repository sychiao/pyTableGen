# Explicit target only. Normal binding builds need neither the RISC-V sources
# nor an llvm-tblgen executable.
if(TARGET llvm-tblgen)
  set(tblgen "$<TARGET_FILE:llvm-tblgen>")
else()
  set(tblgen "${LLVM_TOOLS_BINARY_DIR}/llvm-tblgen${CMAKE_EXECUTABLE_SUFFIX}")
endif()
set(src "${CMAKE_CURRENT_SOURCE_DIR}")
set(out "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(riscv "${LLVM_MAIN_SRC_DIR}/lib/Target/RISCV")
set(includes -I "${src}" -I "${LLVM_MAIN_SRC_DIR}/include" -I "${riscv}")
if(WIN32)
  set(separator "$<SEMICOLON>")
else()
  set(separator ":")
endif()
set(python "${CMAKE_COMMAND}" -E env
    "PYTHONPATH=$<TARGET_FILE_DIR:tablegen>/..${separator}${out}" "${Python3_EXECUTABLE}")
add_custom_target(check-riscv-dla
  COMMAND ${python} -m tablegen.generate "${src}/Bindings.td" ${includes} -o "${out}/DLA.py"
  COMMAND ${python} "${src}/generate.py" "${out}"
  COMMAND ${python} "${src}/verify.py" "${out}" "${tblgen}" ${includes}
  DEPENDS tablegen
  VERBATIM USES_TERMINAL)
