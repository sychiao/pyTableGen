"""Friendly read-only Python API on top of `tablegen.binding`."""

from __future__ import annotations

import logging

try:
    from . import binding
except ImportError:  # pragma: no cover
    logging.warning("Cannot import tablegen.binding native extension")
    binding = None  # type: ignore[assignment]

from .records import Class, Record, RecordKeeper
from .stubgen import stubgen
from .values import Bits, Dag, Op, Unset, VarRef

# Re-export operator opcode enums from the binding so callers can write
# `tg.UnaryOp.NOT` / `tg.BinaryOp.ADD` without reaching into `tg.binding`.
if binding is not None:
    UnaryOp = binding.UnaryOp
    BinaryOp = binding.BinaryOp
else:  # pragma: no cover
    UnaryOp = None  # type: ignore[assignment]
    BinaryOp = None  # type: ignore[assignment]

__all__ = [
    "binding",
    "RecordKeeper",
    "Record",
    "Class",
    "Bits",
    "VarRef",
    "Dag",
    "Op",
    "Unset",
    "UnaryOp",
    "BinaryOp",
    "stubgen",
]
