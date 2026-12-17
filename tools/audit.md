# Auditing the read-only binding

Run from the repository root with LLVM 17.0.6 and 21.1.8 source trees and
configured builds. Use matching libclang, clang++ and Python clang bindings
(tested with Clang 19 and clang==19.1.7). Set LIBCLANG to the shared library.

```sh
PYTHONPATH=build/21/tablegen-binding/python python tools/audit_api.py \
  --libclang "$LIBCLANG" \
  --llvm17 "$BUILD17/include" "$SOURCE17/llvm/include" \
  --llvm21 "$BUILD21/include" "$SOURCE21/llvm/include" \
  > tablegen-binding/BindingAPIList.md
```

The inventory includes top-level Init and RecTy families, RecordKeeper,
Record, RecordVal and SetTheory. It omits constructors, operators, nested
callback types and function templates. Each row groups overloads by name.
Changed means that Clang reports different sets of type spellings, including
constness. Present means the loaded LLVM 21 module exposes the name directly
or by inheritance. It does not guarantee matching overloads or semantics.
Excluded marks mutation, implementation details, raw iteration, diagnostics,
factories and conversions outside the read-only scope. Gap means review needed.
The final column searches Python test source for an attribute of that name
across all classes. A match is a hint only. Use llvm-cov for executable coverage.
