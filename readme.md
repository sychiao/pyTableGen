# py-TableGen

TableGen of LLVM is a awesome tool to describe "Data".
However, write TableGen in C++ with LLVM project is a little "heavy".
py-TableGen provide an binding for tablegen, so we can develop tablegen backend with python.
And we can use python to analysis exists td file(table describption), and edit them.
An python based embedded TableGEn-like language also provide.

## Build and test

Use CMake 3.22+, C++17, Python 3.10+ with development headers, pybind11 and pytest.
LLVM 17 and 21 can be built with LLVM_ENABLE_RTTI=OFF. The extension uses RTTI
for local view classes only. LLVM's classof checks select the Python subtype.
The SetTheory callback adapter is compiled separately without RTTI.

### Standalone

Use an installed LLVM development package including LLVMTableGen, or point
LLVM_DIR at a configured LLVM build after building the LLVMTableGen target.
Use a different build directory per LLVM version.

```sh
python -m pip install pybind11 pytest
BUILD_DIR=build/17 bash build.sh -G Ninja -DLLVM_DIR="$(llvm-config-17 --cmakedir)"
export PYTHONPATH="$PWD/build/17/tablegen-binding/python"
python -c 'import tablegen.binding as tg; print(tg.__file__)'
```

### LLVM external project

From the pyTableGen repository, with LLVM_PROJECT pointing at the upstream
monorepo, run these commands. No symlink or LLVM source edits are needed.

```sh
cmake -S "$LLVM_PROJECT/llvm" -B build/llvm -G Ninja \
  -DLLVM_EXTERNAL_PROJECTS=pytablegen \
  -DLLVM_EXTERNAL_PYTABLEGEN_SOURCE_DIR="$PWD" \
  -DLLVM_ENABLE_RTTI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/llvm --target check-pytablegen --parallel 2
```

Both modes build the extension outside the checkout's Python sources.
The public TableGen parser accepts no macro argument. ParseTableGen prepends
one #define per distinct macro name, so main-file diagnostic line numbers
increase by that count. getLLVMSourceLoc may return an empty string for an
installed package. Pass explicit include directories in that case.

# Progress Record
## TableGen Binding
  - [ ] TableGen Binding Support, LLVMTableGen Coverage should over 50%
    - Workflow
      - [ ] Support pytest/coverage/lcov framework
      - [ ] Standard build/install flow
    - Feature
      - [ ] Support RecordKeeper
      ...
  - [ ] Support Parsing real td file in LLVM Project

Wrapper is 'get record' and DSL is about 'gen record'.
We donot support use 'DSL' to create new class now.
DSL context donot 'dump file' you only can do is 'dump record'

## TableGen Wrapper
  - [ ] Translate object from td to native Python objects
  ...

## TableGen DSL
    TableGen DSL is a python syntax to 'generate' tablegen object.
    
