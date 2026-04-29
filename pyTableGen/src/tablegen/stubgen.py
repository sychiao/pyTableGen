"""Generate `.pyi` stubs from a parsed RecordKeeper.

The output has three layers:

1. One `class C(Bases): <field annotations>` per TD class — this is the
   shape used to narrow records ("a Record of class GPRRegisterClass has
   `Width: int`, `Namespace: str`, ...").
2. Module-level `D: Cls` annotations — typed views of every `def D` if
   the user accesses defs at module level.
3. A typed `Module(RecordKeeper)` subclass that mirrors what M7 exposes
   on a `RecordKeeper` instance: per-name `rk.GPR` / `rk.RegisterClass`
   attributes, plus `@overload`s on `get(...)` and `get_class(...)` so
   keys that aren't valid Python identifiers (e.g. `"and"`, `"123abc"`)
   still narrow.

Runtime behavior is unchanged — stubs are pure typing aid.
"""

from __future__ import annotations

import collections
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
            "from typing import Any, Literal, overload",
            "",
            "from tablegen import Bits, Class, Dag, Op, Record, RecordKeeper, VarRef",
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

    lines.extend(_emit_module(defs, classes, emitted))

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
    return f"{name}: {_most_specific_emitted_base(rec, emitted)}"


def _most_specific_emitted_base(rec: Record, emitted: set[str]) -> str:
    # `getSuperClasses()` is base-first, derived-last; pick the most
    # specific emitted class so `def Bar : Derived<...>` resolves to
    # `Derived` rather than the (also-true) `Base`.
    for b in reversed(rec.bases):
        if _is_emit_safe(b.NAME) and b.NAME in emitted:
            return b.NAME
    return "Record"


def _emit_module(
    defs: list[Record],
    classes: list[Class],
    emitted: set[str],
) -> list[str]:
    """Emit the typed `Module(RecordKeeper)` subclass.

    Mirrors the runtime surface of a parsed RecordKeeper:
      - identifier-friendly def + class names become attributes (so
        `rk.GPR` / `rk.RegisterClass` narrow at the type level)
      - `get` / `get_class` get one `@overload` per most-specific class
        (or one for class names) using `Literal[...]`, so non-identifier
        names like `"and"` / `"123abc"` are still narrowed
    """
    lines = ["class Module(RecordKeeper):"]
    body_started = False

    # 1. def-name attributes (record-side narrowing)
    for rec in defs:
        if not _is_emit_safe(rec.NAME):
            continue
        cls_name = _most_specific_emitted_base(rec, emitted)
        lines.append(f"    {rec.NAME}: {cls_name}")
        body_started = True

    # 2. class-name attributes (Class-wrapper narrowing)
    for cls in classes:
        if cls.NAME in emitted and _is_emit_safe(cls.NAME):
            lines.append(f"    {cls.NAME}: Class")
            body_started = True

    # 3. get() overloads grouped by most-specific class
    by_cls: dict[str, list[str]] = collections.defaultdict(list)
    for rec in defs:
        cls_name = _most_specific_emitted_base(rec, emitted)
        by_cls[cls_name].append(rec.NAME)

    if by_cls:
        if body_started:
            lines.append("")
        for cls_name in sorted(by_cls):
            names = sorted(by_cls[cls_name])
            literal = _format_literal(names)
            lines.append("    @overload")
            lines.append(
                f"    def get(self, key: {literal}) -> {cls_name} | None: ..."
            )
        lines.append("    @overload")
        lines.append(
            "    def get(self, key: str, default: Any = None) -> Record | None: ..."
        )
        body_started = True

    # 4. get_class() overloads
    class_names = sorted(c.NAME for c in classes if c.NAME in emitted)
    if class_names:
        if body_started:
            lines.append("")
        literal = _format_literal(class_names)
        lines.append("    @overload")
        lines.append(
            f"    def get_class(self, key: {literal}) -> Class: ..."
        )
        lines.append("    @overload")
        lines.append("    def get_class(self, key: str) -> Class | None: ...")
        body_started = True

    if not body_started:
        lines.append("    pass")

    return lines


def _format_literal(names: list[str]) -> str:
    """Format `Literal[...]`. Wraps long lists across lines for readability."""
    if not names:
        return "Literal[()]"  # never used in practice
    rendered = [repr(n) for n in names]
    one_line = "Literal[" + ", ".join(rendered) + "]"
    # Pyright copes fine with very long single-line Literals; only wrap
    # past a generous threshold so test fixtures stay diffable.
    if len(one_line) <= 200:
        return one_line
    inner = ",\n        ".join(rendered)
    return f"Literal[\n        {inner},\n    ]"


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
