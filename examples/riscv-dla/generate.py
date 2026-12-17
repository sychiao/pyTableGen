"""Instantiate the RV32 Xdla specification against the generated DLA module."""

import sys
from pathlib import Path

import DLA
from tablegen import Emitter

CUSTOM_0 = 0x0B
REGISTERS = tuple(f"m{i}" for i in range(8))
# Mnemonic, funct3, TableGen template, additional template arguments.
INSTRUCTIONS = (
    ("mset", 0, DLA.DLASet, ()),
    ("mget", 1, DLA.DLAGet, ()),
    ("mzero", 2, DLA.DLAZero, ()),
    ("madd", 3, DLA.DLABinary, (False,)),
    ("mmacc", 4, DLA.DLABinary, (True,)),
)


def generate(directory: Path):
    td = Emitter(directory / "CustomizeRISCV.td")
    td.include("RISCV.td")
    td.include("DLATemplates.td")
    with td.subfile("DLARegisterInfo.td") as regs:
        members: list[DLA.Register] = [
            regs.add(name.upper(), DLA.DLAReg(enc, name))
            for enc, name in enumerate(REGISTERS)
        ]
        mr = regs.add("MR", DLA.DLARegisterClass(members))

    with td.subfile("DLAInstrInfo.td") as insts:
        for name, fn, template, args in INSTRUCTIONS:
            insts.add(name.upper(), template(mr, CUSTOM_0, fn, name, *args))
    td.write()


if __name__ == "__main__":
    generate(Path(sys.argv[1]))
