"""Read-only Python value types produced by the wrapper.

Each of these stands in for one of TableGen's `Init` shapes. They are all
immutable (frozen dataclasses or singletons) so a `Record`'s field cache
can hand them out without defensive copying.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Any, ClassVar, Iterator


class _UnsetType:
    """Singleton for TableGen's `?` (unset) value."""

    _instance: ClassVar["_UnsetType | None"] = None

    def __new__(cls) -> "_UnsetType":
        if cls._instance is None:
            cls._instance = super().__new__(cls)
        return cls._instance

    def __repr__(self) -> str:
        return "Unset"

    def __bool__(self) -> bool:
        return False


Unset: _UnsetType = _UnsetType()


@dataclass(frozen=True)
class VarRef:
    """Reference to a template arg or named field — `$name` or `$name{bit}`."""

    name: str
    bit: int | None = None

    def __repr__(self) -> str:
        if self.bit is None:
            return f"${self.name}"
        return f"${self.name}{{{self.bit}}}"


class _BitsAlias:
    """Result of `Bits[N]` — a typing-only annotation tag."""

    __slots__ = ("n",)

    def __init__(self, n: int) -> None:
        self.n = n

    def __repr__(self) -> str:
        return f"Bits[{self.n}]"

    def __eq__(self, other: object) -> bool:
        return isinstance(other, _BitsAlias) and other.n == self.n

    def __hash__(self) -> int:
        return hash(("Bits", self.n))


@dataclass(frozen=True)
class Bits:
    """A frozen LSB-first bit sequence.

    Each element is `bool`, `VarRef` (for `$x{i}` references), or `Unset`.
    `Bits[N]` is a typing alias usable in field type annotations.
    """

    bits: tuple

    def __post_init__(self) -> None:
        if not isinstance(self.bits, tuple):
            object.__setattr__(self, "bits", tuple(self.bits))

    def __len__(self) -> int:
        return len(self.bits)

    def __iter__(self) -> Iterator[Any]:
        return iter(self.bits)

    def __getitem__(self, i: int) -> Any:
        return self.bits[i]

    def __repr__(self) -> str:
        return "Bits(0b" + "".join(self._fmt(b) for b in reversed(self.bits)) + ")"

    @staticmethod
    def _fmt(b: Any) -> str:
        if isinstance(b, bool):
            return "1" if b else "0"
        if b is Unset:
            return "?"
        return f"<{b!r}>"

    def __class_getitem__(cls, n: int) -> _BitsAlias:
        return _BitsAlias(n)


@dataclass(frozen=True)
class Dag:
    """A TableGen DAG: `(op arg0:$name0, arg1:$name1, ...)`.

    `args` and `names` are parallel tuples; `names[i]` is the slot name for
    `args[i]` (`None` if the operand wasn't named).
    """

    op: Any
    args: tuple
    names: tuple

    def __post_init__(self) -> None:
        if len(self.args) != len(self.names):
            raise ValueError("Dag.args and Dag.names must be parallel")

    def __repr__(self) -> str:
        parts = []
        for a, n in zip(self.args, self.names):
            parts.append(f"{a!r}:${n}" if n else repr(a))
        return f"({self.op!r} {', '.join(parts)})"


@dataclass(frozen=True)
class Op:
    """View of a TableGen operator expression — un/bin/tern.

    `opcode` is the underlying binding enum (`UnaryOp` / `BinaryOp` /
    `TernaryOp`); use `op.opcode.name` for a readable string.
    """

    arity: int
    opcode: Any
    operands: tuple

    @classmethod
    def un(cls, opcode: Any, x: Any) -> "Op":
        return cls(1, opcode, (x,))

    @classmethod
    def bin(cls, opcode: Any, x: Any, y: Any) -> "Op":
        return cls(2, opcode, (x, y))

    @classmethod
    def tern(cls, opcode: Any, x: Any, y: Any, z: Any) -> "Op":
        return cls(3, opcode, (x, y, z))

    def __repr__(self) -> str:
        kind = ("un", "bin", "tern")[self.arity - 1]
        name = getattr(self.opcode, "name", repr(self.opcode))
        return f"Op.{kind}({name}, {', '.join(repr(o) for o in self.operands)})"


__all__ = ["Bits", "VarRef", "Dag", "Op", "Unset"]
