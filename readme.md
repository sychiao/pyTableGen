# pyTableGen

Use Python to parse LLVM TableGen files, inspect records and implement
backends. The binding exposes read-only views of parsed records.

See the [RV32 DLA example](examples/riscv-dla/README.md) for Python instantiation,
completion stubs, multi-file emission and LLVM backend checks.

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

## Lifetime and API changes

Each handle keeps its parse context alive, including source buffers.
A record, field, type, initializer or source location can outlive the Python
RecordKeeper object. Repeated lookups may produce different Python objects.
Use record IDs within a single context for comparisons.

RecordMap and returned vectors are read-only snapshots. Indexing and iteration
copy handles. StringVector remains mutable for constructing arguments.
A SetTheory instance caches records from one context. Use a fresh SetTheory
for another parse. Expanders cannot replace themselves while running.

ConstructRecord evaluates template arguments from the same context. Results
are private to that context and never appear in getDefs or derived-definition
queries. Interned initializers can still reference these instances, so their
storage is reclaimed with the context. For large batches, release all related
handles between batches.

## Native checks

On Linux use matching Clang, compiler-rt, llvm-profdata and llvm-cov tools on
PATH, plus Ninja, clang-format and clang-tidy. Use a separate build directory
for each LLVM package. The checks instrument pyTableGen itself. LLVM and
Python do not need to be rebuilt with instrumentation.

```sh
BUILD_DIR=build/checks bash tools/check.sh -DLLVM_DIR="$PWD/build/llvm/lib/cmake/llvm"
```

This runs format-pytablegen, coverage-pytablegen (which depends on
check-pytablegen) and tidy-pytablegen. The HTML report is in
build/checks/tablegen-binding/coverage/index.html. For an individual check
run `cmake --build build/checks --target tidy-pytablegen`, for example.

The CMake options PYTABLEGEN_COVERAGE and PYTABLEGEN_SANITIZERS are independent.
They default to OFF for normal builds. Enable CMAKE_EXPORT_COMPILE_COMMANDS
for clang-tidy. The sanitizer target preloads ASan into the test interpreter
and runs LeakSanitizer after garbage collection, before interpreter teardown.
UBSan halts on errors. Its vptr check requires LLVM RTTI and is excluded.

## Diagnostics

Use `tablegen.binding.parse(filename, include_dirs=(), macros=())` for Python
exceptions. Missing input raises OSError, ordinary parser diagnostics raise
SyntaxError with filename, line, offset and text, and warnings use UserWarning.
The strict entry point adjusts main-file line numbers for macro prefixes.
ParseTableGen keeps returning None for file and parse errors.
LLVM fatal exits and assertions are outside the SourceMgr diagnostic callback.
Use process isolation for untrusted input.

## Reading records

Record typed getters validate field names and types before calling LLVM.
Missing fields raise KeyError and mismatches raise TypeError. Optional string
and def getters return None for absent or unset fields. getValueAsBitOrUnset
returns None for an unset bit. Direct superclasses are in declaration order.
Source locations expose filename and one-based line and column. LLVM 17 has
no dump metadata or multiclass flag, so getDumps returns [] and isMultiClass
returns False there.

## Expression inspection

Inspect unresolved expressions on a class through getValueInit. getOperand
takes a zero-based index, and unary operations also accept no index.
CondOpInit.getCondAndVals and DagInit.getArgAndNames return ordered pairs.
TernOpInit.getOpcode returns a TernaryOp. Opcode members follow the LLVM
version used to build the extension. InstancesOpInit requires LLVM 21.
The stubs describe the union of both supported versions.

## Evaluating TableGen sets

SetTheory.evaluate accepts a single Init or an iterable of initializers.
It returns a RecordVector with duplicates removed in first-seen order.
SetTheory.expand returns None when a record has no matching expander.

```python
st = tg.SetTheory()
st.addFieldExpander("Group", "members")
st.addOperator("reverse", lambda theory, dag: theory.evaluate(dag.getArgs()[::-1]))
records = st.evaluate(keeper.getDef("Example").getValueAsDag("expression"))
```

Operators receive (theory, dag) and return an iterable of records from that
theory's context or None. Changing registrations invalidates cached expansions.
Callback failures propagate to Python after LLVM returns and discard partially
cached results. Field names are owned by the adapter. The built-in sequence
operator accepts one %d or %u decimal placeholder and a positive stride.
Invalid set expressions raise Python exceptions before LLVM's fatal diagnostics.
