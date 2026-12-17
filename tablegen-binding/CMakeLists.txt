configure_file(LLVMSource.cpp.in LLVMSource.cpp @ONLY)
pybind11_add_module(tablegen MODULE NO_EXTRAS
  main_module.cpp ${CMAKE_CURRENT_BINARY_DIR}/LLVMSource.cpp
  lib/RecordKeeper.cpp lib/Init.cpp lib/Record.cpp lib/RecTy.cpp
  lib/SetTheory.cpp lib/Expander.cpp)
target_compile_features(tablegen PRIVATE cxx_std_17)
target_include_directories(tablegen PRIVATE include)
target_include_directories(tablegen SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS})
target_link_libraries(tablegen PRIVATE LLVMTableGen LLVMSupport)
set_target_properties(tablegen PROPERTIES OUTPUT_NAME binding
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/python/tablegen")

# Only the adapter derives from LLVM polymorphic types.
if(MSVC)
  target_compile_options(tablegen PRIVATE /GR /EHsc)
  set_source_files_properties(lib/Expander.cpp PROPERTIES COMPILE_OPTIONS /GR-)
else()
  target_compile_options(tablegen PRIVATE -frtti -fexceptions)
  set_source_files_properties(lib/Expander.cpp PROPERTIES COMPILE_OPTIONS -fno-rtti)
endif()

option(PYTABLEGEN_SANITIZERS "Instrument the Python module with ASan and UBSan" OFF)
option(PYTABLEGEN_COVERAGE "Collect Clang source coverage of the Python module" OFF)
set(test_env "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python")
if(PYTABLEGEN_SANITIZERS OR PYTABLEGEN_COVERAGE)
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Use Clang on Linux for the instrumentation targets")
  endif()
  target_compile_options(tablegen PRIVATE -gline-tables-only -fno-omit-frame-pointer)
endif()
if(PYTABLEGEN_SANITIZERS)
  # Python itself is unsanitized. Preload the matching ASan runtime first.
  execute_process(COMMAND "${CMAKE_CXX_COMPILER}"
    "-print-file-name=libclang_rt.asan-${CMAKE_SYSTEM_PROCESSOR}.so"
    OUTPUT_VARIABLE asan OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT EXISTS "${asan}")
    message(FATAL_ERROR "Missing compiler-rt ASan runtime for ${CMAKE_CXX_COMPILER}")
  endif()
  # vptr requires typeinfo missing from LLVM built with RTTI disabled.
  set(leak_check --lsan)
  target_compile_options(tablegen PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=all -fno-sanitize=vptr)
  target_link_options(tablegen PRIVATE -fsanitize=address,undefined -shared-libasan)
  list(APPEND test_env "LD_PRELOAD=${asan}" "PYTHONMALLOC=malloc" "UBSAN_OPTIONS=print_stacktrace=1")
endif()
if(PYTABLEGEN_COVERAGE)
  target_compile_options(tablegen PRIVATE -fprofile-instr-generate -fcoverage-mapping)
  target_link_options(tablegen PRIVATE -fprofile-instr-generate)
  list(APPEND test_env "LLVM_PROFILE_FILE=${CMAKE_CURRENT_BINARY_DIR}/binding.profraw")
  find_program(PROFDATA llvm-profdata REQUIRED)
  find_program(COV llvm-cov REQUIRED)
endif()
add_custom_target(check-pytablegen
  COMMAND ${CMAKE_COMMAND} -E env ${test_env}
    "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/check_binding.py"
    $<TARGET_FILE:tablegen> "${CMAKE_CURRENT_SOURCE_DIR}/../pyTableGen/tests" ${leak_check}
  DEPENDS tablegen USES_TERMINAL VERBATIM)
if(PYTABLEGEN_COVERAGE)
  add_custom_target(coverage-pytablegen
    COMMAND ${PROFDATA} merge -sparse binding.profraw -o binding.profdata
    COMMAND ${COV} report $<TARGET_FILE:tablegen> -instr-profile=binding.profdata
      "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMAND ${COV} show $<TARGET_FILE:tablegen> -instr-profile=binding.profdata
      -format=html -output-dir=coverage "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS check-pytablegen VERBATIM)
endif()

file(GLOB binding_cpp CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lib/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/main_module.cpp")
file(GLOB binding_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")
add_custom_target(format-pytablegen
  COMMAND clang-format --dry-run --Werror ${binding_cpp} ${binding_headers}
  VERBATIM)
add_custom_target(tidy-pytablegen
  COMMAND clang-tidy -p "${CMAKE_BINARY_DIR}" ${binding_cpp}
  VERBATIM USES_TERMINAL)

# Keep modules and type information alongside the matching native extension.
set(package_dir "${CMAKE_CURRENT_SOURCE_DIR}/../pyTableGen/src/tablegen")
file(GLOB python_sources CONFIGURE_DEPENDS "${package_dir}/*.py" "${package_dir}/*.pyi")
foreach(source IN LISTS python_sources)
  get_filename_component(filename "${source}" NAME)
  configure_file("${source}" "python/tablegen/${filename}" COPYONLY)
endforeach()
