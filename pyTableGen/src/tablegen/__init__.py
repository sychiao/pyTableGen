"""Friendly read-only Python API on top of `tablegen.binding`."""

from __future__ import annotations

import logging

try:
    from . import binding
except ImportError:  # pragma: no cover
    logging.warning("Cannot import tablegen.binding native extension")
    binding = None  # type: ignore[assignment]

from .records import Class, Record, RecordKeeper
from .values import Bits, Dag, Op, Unset, VarRef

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
]
