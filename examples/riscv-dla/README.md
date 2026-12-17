# RV32 Xdla matrix extension

This example adds eight 512-bit matrix registers and five instructions to the
RISC-V TableGen input. It uses the upstream target without editing its files.

## Run

Use a non-instrumented pyTableGen build and a matching LLVM 17 or 21 source
and build tree. For a standalone build, from the repository root run

```sh
cmake --build "$LLVM_BUILD" --target llvm-tblgen
cmake -S . -B build -G Ninja -DLLVM_DIR="$LLVM_BUILD/lib/cmake/llvm"
cmake --build build --target check-riscv-dla
```

With pyTableGen configured as an LLVM external project, run
`cmake --build "$LLVM_BUILD" --target check-riscv-dla` directly.
The standalone output directory is `build/examples/riscv-dla/generated/`.
In external mode look under `tools/pytablegen/examples/riscv-dla/generated/`
in the LLVM build.

## How the files fit together

1. [Bindings.td](Bindings.td) includes upstream `RISCV.td` and the handwritten
   [DLATemplates.td](DLATemplates.td). These define the available classes,
   operand DAGs, tied operands, and encoding layouts.
2. `python -m tablegen.generate` reads this input and writes `DLA.py` and
   `DLA.pyi`. Add the generated directory and the binding's build-tree
   `python/` directory to your editor's import paths for completion.
3. [generate.py](generate.py) selects the register names, opcode, instruction
   names, function codes and template arguments. It instantiates classes and
   emits definitions into two subfiles. For example, the register class
   receives the eight named handles, and each instruction receives that class.
4. [verify.py](verify.py) reopens the generated entry point with the binding,
   checks encodings and constraints, then runs the register-info, instr-info,
   emitter and disassembler backends. Each invocation takes a single input.

```tablegen
include "RISCV.td"
include "DLATemplates.td"
include "DLARegisterInfo.td"
include "DLAInstrInfo.td"
```

Pass the generated directory, this example directory, LLVM's `include` and
`lib/Target/RISCV` as include paths when reusing `CustomizeRISCV.td`.
The generated Python module reopens the original source by absolute path.
Regenerate it after moving the checkout.

## Instruction contract

M0 through M7 each hold a 4 × 4 matrix of 32-bit integers in row-major order.
The 4-bit index selects lane `4 * row + column`. Arithmetic wraps modulo
2^32. All inputs use the values before the instruction executes.

| funct3 | Assembly | Operation |
|---|---|---|
| 0 | `mset m0, x1, 3` | Replace lane 3 of M0 with X1 and preserve the other lanes |
| 1 | `mget x1, m0, 3` | Copy lane 3 of M0 to X1 |
| 2 | `mzero m0` | Clear all lanes of M0 |
| 3 | `madd m0, m1, m2` | Add M1 and M2 element by element into M0 |
| 4 | `mmacc m0, m1, m2` | Accumulate the matrix product of M1 and M2 into M0 |

All five encodings use CUSTOM-0 (0x0B), funct7 zero and funct3 in bits 14–12.
The destination uses bits 11–7. Source registers use bits 19–15 and 24–20.
Matrix indices occupy the low three bits of each register field. MSET and MGET
put the lane index in bits 23–20. Unused bits are zero. MSET and MMACC tie
the old destination input to the output.

The example checks TableGen generation only. A complete toolchain would
also need feature selection, assembler support, a matrix register decoder,
dispatch to the separate Xdla decoder table, and code generation rules.
The arithmetic contract above documents the proposed hardware semantics.
