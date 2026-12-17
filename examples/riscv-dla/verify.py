"""Exercise the generated entry point with LLVM's RISC-V backends."""

import re
import subprocess
import sys
from pathlib import Path

from tablegen import binding as tg

# Expected output followed by inputs in MachineInstr order.
OPERANDS = {
    "MSET": ("MR", "MR", "GPR", "uimm4"),
    "MGET": ("GPR", "MR", "uimm4"),
    "MZERO": ("MR",),
    "MADD": ("MR", "MR", "MR"),
    "MMACC": ("MR", "MR", "MR", "MR"),
}


def check_records(entry, paths):
    rk = tg.parse(str(entry), paths)
    for i in range(8):
        reg = rk.getDef(f"M{i}")
        assert reg.getValueAsString("AsmName") == f"m{i}"
        assert bits(reg.getValueAsBitsInit("HWEncoding"), 0, 3) == i
    assert rk.getDef("MR").isSubClassOf("RegisterClass")
    for fn, name in enumerate(OPERANDS):
        record = rk.getDef(name)
        operands = tuple(
            arg.getDef().getName()
            for field in ("OutOperandList", "InOperandList")
            for arg in record.getValueAsDag(field).getArgs()
        )
        assert operands == OPERANDS[name], (name, operands)
        inst = record.getValueAsBitsInit("Inst")
        assert bits(inst, 0, 7) == 0x0B
        assert bits(inst, 12, 3) == fn
        assert bits(inst, 25, 7) == 0
        assert record.getValueAsString("AsmString").startswith(name.lower())
        tied = record.getValueAsString("Constraints")
        assert tied == ("$md = $old" if name in ("MSET", "MMACC") else "")


def bits(init, offset, count):
    return sum(int(init.getBit(offset + i).getValue()) << i for i in range(count))


def check_output(action, output):
    text = output.read_text(encoding="utf-8")
    expected = (
        ["MRRegClassID", *(f"M{i}" for i in range(8))]
        if action == "register-info"
        else OPERANDS
    )
    for name in expected:
        assert re.search(rf"\b{name}\b", text), (action, name)


def main(directory, tool, *includes):
    out = Path(directory)
    entry = out / "CustomizeRISCV.td"
    flags = ["-I", directory, *includes]
    check_records(entry, flags[1::2])
    for action in ("register-info", "emitter", "disassembler", "instr-info"):
        output = out / f"{action}.inc"
        print(f"Running {tool} -gen-{action}", flush=True)
        subprocess.run(
            [tool, *flags, f"-gen-{action}", entry, "-o", output], check=True
        )
        check_output(action, output)


if __name__ == "__main__":
    main(*sys.argv[1:])
