cmake_minimum_required(VERSION 3.22)
project(pyTableGen LANGUAGES C CXX)

if(NOT TARGET LLVMTableGen)
  find_package(LLVM REQUIRED CONFIG)
  set(LLVM_MAIN_SRC_DIR "${LLVM_BUILD_MAIN_SRC_DIR}")
endif()
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter Development.Module)
set(PYBIND11_FINDPYTHON ON)
execute_process(COMMAND "${Python3_EXECUTABLE}" -m pybind11 --cmakedir
  OUTPUT_VARIABLE pybind11_hint OUTPUT_STRIP_TRAILING_WHITESPACE)
find_package(pybind11 CONFIG REQUIRED HINTS "${pybind11_hint}")
add_subdirectory(tablegen-binding)
add_subdirectory(examples/riscv-dla)
