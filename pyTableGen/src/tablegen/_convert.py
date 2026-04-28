"""Conversion helpers between `tablegen.binding` and the friendly API.

`init_to_value(init, keeper)` maps every concrete `Init` subtype to the
matching python/value object from `values.py`. `rectype_to_type(t, keeper)`
does the same for `RecTy` -> python type annotation.

These two functions are the only place the raw binding leaks through.
"""

from __future__ import annotations

from typing import Any, TYPE_CHECKING

from . import binding
from .values import Bits, Dag, Op, Unset, VarRef

if TYPE_CHECKING:
    from .records import RecordKeeper


def init_to_value(init: Any, keeper: "RecordKeeper") -> Any:
    """Convert a tablegen `Init` to a friendly Python value."""
    if isinstance(init, binding.IntInit):
        return init.getValue()
    if isinstance(init, binding.BitInit):
        return bool(init.getValue())
    if isinstance(init, binding.StringInit):
        return init.getAsUnquotedString()
    if isinstance(init, binding.UnsetInit):
        return Unset
    if isinstance(init, binding.VarBitInit):
        bv = init.getBitVar()
        if isinstance(bv, binding.VarInit):
            return VarRef(bv.getName(), bit=init.getBitNum())
        return VarRef(bv.getAsString(), bit=init.getBitNum())
    if isinstance(init, binding.VarInit):
        return VarRef(init.getName())
    if isinstance(init, binding.BitsInit):
        n = init.getNumBits()
        return Bits(tuple(init_to_value(init.getBit(i), keeper) for i in range(n)))
    if isinstance(init, binding.ListInit):
        return tuple(init_to_value(e, keeper) for e in init.getValues())
    if isinstance(init, binding.DefInit):
        return keeper._record_for(init.getDef())
    if isinstance(init, binding.DagInit):
        op_v = init_to_value(init.getOperator(), keeper)
        args = tuple(init_to_value(a, keeper) for a in init.getArgs())
        names = tuple(
            (n.getAsUnquotedString() if n is not None else None)
            for n in init.getArgNames()
        )
        return Dag(op_v, args, names)
    if isinstance(init, binding.UnOpInit):
        return Op.un(init.getOpcode(), init_to_value(init.getOperand(), keeper))
    if isinstance(init, binding.BinOpInit):
        return Op.bin(
            init.getOpcode(),
            init_to_value(init.getLHS(), keeper),
            init_to_value(init.getRHS(), keeper),
        )
    if isinstance(init, binding.TernOpInit):
        return Op.tern(
            init.getOpcode(),
            init_to_value(init.getLHS(), keeper),
            init_to_value(init.getMHS(), keeper),
            init_to_value(init.getRHS(), keeper),
        )
    return init.getAsString()


def rectype_to_type(t: Any, keeper: "RecordKeeper") -> Any:
    """Convert a tablegen `RecTy` to a friendly Python type annotation."""
    if isinstance(t, binding.IntRecTy):
        return int
    if isinstance(t, binding.BitRecTy):
        return bool
    if isinstance(t, binding.StringRecTy):
        return str
    if isinstance(t, binding.BitsRecTy):
        return Bits[t.getNumBits()]
    if isinstance(t, binding.ListRecTy):
        return list[rectype_to_type(t.getElementType(), keeper)]
    if isinstance(t, binding.DagRecTy):
        return Dag
    if isinstance(t, binding.RecordRecTy):
        classes = list(t.getClasses())
        if not classes:
            return Any
        return keeper._class_for(classes[0])
    return Any


__all__ = ["init_to_value", "rectype_to_type"]
