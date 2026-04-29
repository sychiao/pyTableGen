"""CLI entry point: `python -m tablegen <subcommand>`.

Subcommands
-----------
stubgen  Parse a TD file and emit a `.pyi` stub for IDE/type-checker use.
"""

from __future__ import annotations

import argparse
import pathlib
import sys

from .records import RecordKeeper
from .stubgen import stubgen


def _stubgen_cmd(args: argparse.Namespace) -> int:
    rk = RecordKeeper.parse(
        args.input,
        include_dirs=args.include_dir,
        defines=args.define,
    )
    out = stubgen(rk)
    if args.output:
        pathlib.Path(args.output).write_text(out, encoding="utf-8")
    else:
        sys.stdout.write(out)
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="python -m tablegen",
        description="Friendly TableGen tooling.",
    )
    sub = parser.add_subparsers(dest="cmd", required=True)

    sg = sub.add_parser("stubgen", help="emit a .pyi stub from a TD file")
    sg.add_argument("input", help="TableGen file to parse")
    sg.add_argument(
        "-o",
        "--output",
        help="Write stub to this path (default: stdout)",
    )
    sg.add_argument(
        "-I",
        "--include-dir",
        action="append",
        default=[],
        help="Add an include directory (repeatable)",
    )
    sg.add_argument(
        "-D",
        "--define",
        action="append",
        default=[],
        help="Pre-define a preprocessor macro (repeatable)",
    )
    sg.set_defaults(func=_stubgen_cmd)

    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == "__main__":
    raise SystemExit(main())
