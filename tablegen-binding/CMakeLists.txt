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
add_custom_target(check-pytablegen
  COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
    "${Python3_EXECUTABLE}" -m pytest -q "${CMAKE_CURRENT_SOURCE_DIR}/../pyTableGen/tests"
  DEPENDS tablegen USES_TERMINAL)
