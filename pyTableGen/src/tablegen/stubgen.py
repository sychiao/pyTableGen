"""Generate `.pyi` stubs from a parsed RecordKeeper.

The output is a Python type-checker hint file: every TableGen `class C`
becomes a Python `class C(Bases)` with field annotations, and every TD
`def D : Cls<...>` becomes a module-level `D: Cls` declaration. Combined
with M7's `RecordKeeper.__getattr__`, this lets `rk.GPR.Namespace`
autocomplete in editors / get narrowed to `str` by mypy / pyright.

The runtime behavior is unchanged — stubs are pure typing aid.
"""

from __future__ import annotations

import keyword
from typing import Any, Iterable

from .records import Class, Record, RecordKeeper
from .values import Dag, Op, VarRef, _BitsAlias


def stubgen(rk: RecordKeeper, *, header: str = "") -> str:
    """Render a `.pyi` source string for `rk`.

    `header` is prepended verbatim (typically a docstring or comment).
    """
    classes = list(rk.classes())
    defs = list(rk.defs())

    lines: list[str] = []
    if header:
        lines.append(header.rstrip())
        lines.append("")
    lines.extend(
        [
            '"""Auto-generated TableGen stub. Do not edit."""',
            "from __future__ import annotations",
            "",
            "from tablegen import Bits, Class, Dag, Op, Record, VarRef",
            "from typing import Any",
            "",
        ]
    )

    sorted_classes = _topo_sort(classes)
    emitted: set[str] = set()
    for cls in sorted_classes:
        block = _emit_class(cls, emitted)
        if block is not None:
            lines.extend(block)
            lines.append("")
            emitted.add(cls.NAME)

    if defs:
        lines.append("# def annotations")
        for rec in defs:
            line = _emit_def(rec, emitted)
            if line is not None:
                lines.append(line)
        lines.append("")

    return "\n".join(lines)


def _is_emit_safe(name: str) -> bool:
    return name.isidentifier() and not keyword.iskeyword(name)


def _topo_sort(classes: Iterable[Class]) -> list[Class]:
    classes = list(classes)
    by_name = {c.NAME: c for c in classes}
    visited: set[str] = set()
    result: list[Class] = []

    def visit(c: Class) -> None:
        if c.NAME in visited:
            return
        visited.add(c.NAME)
        for b in c.bases:
            if b.NAME in by_name:
                visit(by_name[b.NAME])
        result.append(c)

    for c in classes:
        visit(c)
    return result


def _emit_class(cls: Class, emitted: set[str]) -> list[str] | None:
    name = cls.NAME
    if not _is_emit_safe(name):
        return None

    base_names: list[str] = []
    for b in cls.bases:
        if _is_emit_safe(b.NAME) and b.NAME in emitted:
            base_names.append(b.NAME)
    if not base_names:
        base_names = ["Class"]

    body: list[str] = []
    template_args = cls.template_args
    if template_args:
        body.append(
            "    # template args: "
            + ", ".join(
                f"{n}: {_format_type(t)}" for n, t in template_args.items()
            )
        )
    for fname, ftype in cls.fields.items():
        if not _is_emit_safe(fname):
            continue
        body.append(f"    {fname}: {_format_type(ftype)}")

    if not body:
        body.append("    pass")

    return [f"class {name}({', '.join(base_names)}):"] + body


def _emit_def(rec: Record, emitted: set[str]) -> str | None:
    name = rec.NAME
    if not _is_emit_safe(name):
        return None
    # `getSuperClasses()` is base-first, derived-last; pick the most
    # specific emitted class so `def Bar : Derived<...>` annotates as
    # `Derived` rather than the (also-true) `Base`.
    bases = rec.bases
    cls_name = "Record"
    for b in reversed(bases):
        if _is_emit_safe(b.NAME) and b.NAME in emitted:
            cls_name = b.NAME
            break
    return f"{name}: {cls_name}"


def _format_type(t: Any) -> str:
    if t is int:
        return "int"
    if t is bool:
        return "bool"
    if t is str:
        return "str"
    if t is Dag:
        return "Dag"
    if t is Op:
        return "Op"
    if t is VarRef:
        return "VarRef"
    if t is Any:
        return "Any"
    if isinstance(t, _BitsAlias):
        return "Bits"
    if isinstance(t, Class):
        return t.NAME if _is_emit_safe(t.NAME) else "Class"
    origin = getattr(t, "__origin__", None)
    if origin is list:
        args = getattr(t, "__args__", ())
        inner = _format_type(args[0]) if args else "Any"
        return f"list[{inner}]"
    return "Any"


__all__ = ["stubgen"]
