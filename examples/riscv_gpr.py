"""Show GPR register-class info from RISCV.td.

Run with the location of an LLVM source tree:

    LLVM_SRC=~/llvm-dev/llvm-project python examples/riscv_gpr.py

Or place an `llvm-project` clone next to this repo and the script will
auto-discover it.
"""

from __future__ import annotations

import os
import pathlib
import sys

import tablegen as tg


def find_llvm_source() -> pathlib.Path | None:
    if env := os.environ.get("LLVM_SRC"):
        return pathlib.Path(env).expanduser().resolve()

    here = pathlib.Path(__file__).resolve()
    for ancestor in here.parents:
        candidate = ancestor / "llvm-project"
        if (candidate / "llvm" / "lib" / "Target" / "RISCV" / "RISCV.td").is_file():
            return candidate
        candidate = ancestor.parent / "llvm-project"
        if (candidate / "llvm" / "lib" / "Target" / "RISCV" / "RISCV.td").is_file():
            return candidate
    return None


def fmt(value: object, width: int = 100) -> str:
    s = repr(value)
    return s if len(s) <= width else s[: width - 3] + "..."


def show_record(rec: tg.Record) -> None:
    print(f"=== {rec.NAME} ===")
    print(f"  bases : {', '.join(c.NAME for c in rec.bases) or '(none)'}")
    print(f"  fields:")
    for name, value in rec.fields.items():
        print(f"    {name:24s} = {fmt(value)}")


def main() -> int:
    llvm = find_llvm_source()
    if llvm is None:
        print(
            "error: could not find an llvm-project checkout. "
            "Set LLVM_SRC or place llvm-project next to this repo.",
            file=sys.stderr,
        )
        return 1

    riscv_dir = llvm / "llvm" / "lib" / "Target" / "RISCV"
    riscv_td = riscv_dir / "RISCV.td"
    print(f"Loading {riscv_td}")

    rk = tg.RecordKeeper.parse(
        riscv_td,
        include_dirs=[
            str(llvm / "llvm" / "include"),
            str(riscv_dir),
        ],
    )
    print(f"  parsed {len(rk)} defs\n")

    # M7: module-style attribute access on the keeper.
    try:
        gpr = rk.GPR
    except AttributeError:
        print("error: GPR not found in parsed records", file=sys.stderr)
        return 1
    if not gpr.is_a("RegisterClass"):
        print("error: GPR is not a RegisterClass", file=sys.stderr)
        return 1

    show_record(gpr)
    print()

    rc_records = list(rk.derived_from("RegisterClass"))
    print(f"=== {len(rc_records)} RegisterClasses in RISCV.td ===")
    for rc in rc_records:
        # Use Namespace + Size + a couple of trait flags for a 1-line summary.
        ns = rc.fields.get("Namespace", "?")
        size = rc.fields.get("Size", "?")
        align = rc.fields.get("Alignment", "?")
        nmembers = len(rc.MemberList.args) if hasattr(rc.MemberList, "args") else "?"
        print(
            f"  {rc.NAME:18s}  ns={ns:8s}  "
            f"size={size:>4}  align={align:>3}  "
            f"members~{nmembers}"
        )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
