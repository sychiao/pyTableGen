"""Friendly read-only wrappers over `tablegen.binding`."""

from __future__ import annotations

import keyword
import os
import tempfile
from types import MappingProxyType
from typing import Any, Iterator, Mapping, TypeVar

from . import _convert, binding


__all__ = ["RecordKeeper", "Record", "Class"]


_RecordT = TypeVar("_RecordT", bound="Record")


class RecordKeeper:
    """Read-only view of a parsed `binding.RecordKeeper`.

    Lookup by name uses `.get()` or `name in keeper`. Subscript access
    (`keeper["Name"]`) is intentionally not provided — the DSL extension
    will give attribute access (`keeper.Name`) the same role.
    """

    def __init__(self, raw: Any) -> None:
        self._raw = raw
        self._records: dict[str, Record] = {}
        self._classes: dict[str, Class] = {}

    @classmethod
    def parse(
        cls,
        path: str | os.PathLike,
        *,
        include_dirs: tuple[str, ...] | list[str] = (),
        defines: tuple[str, ...] | list[str] = (),
    ) -> "RecordKeeper":
        raw = binding.ParseTableGen(
            os.fspath(path), list(include_dirs), list(defines)
        )
        if raw is None:
            raise RuntimeError(f"Failed to parse TableGen file: {path}")
        return cls(raw)

    @classmethod
    def parse_string(
        cls,
        source: str,
        *,
        include_dirs: tuple[str, ...] | list[str] = (),
        defines: tuple[str, ...] | list[str] = (),
    ) -> "RecordKeeper":
        with tempfile.NamedTemporaryFile(
            "w", suffix=".td", delete=False, encoding="utf-8"
        ) as f:
            f.write(source)
            tmp = f.name
        try:
            return cls.parse(tmp, include_dirs=include_dirs, defines=defines)
        finally:
            os.unlink(tmp)

    @property
    def input_filename(self) -> str:
        return self._raw.getInputFilename()

    def __contains__(self, name: str) -> bool:
        return self._raw.getDef(name) is not None

    def get(self, name: str, default: Any = None) -> "Record | Any":
        rec = self._records.get(name)
        if rec is not None:
            return rec
        raw = self._raw.getDef(name)
        if raw is None:
            return default
        return self._record_for(raw)

    def __iter__(self) -> Iterator[str]:
        return iter(self._raw.getDefs().keys())

    def __len__(self) -> int:
        return len(self._raw.getDefs())

    def defs(self) -> Iterator["Record"]:
        for raw in self._raw.getDefs().values():
            yield self._record_for(raw)

    def classes(self) -> Iterator["Class"]:
        for raw in self._raw.getClasses().values():
            yield self._class_for(raw)

    def get_class(self, name: str) -> "Class | None":
        cls = self._classes.get(name)
        if cls is not None:
            return cls
        raw = self._raw.getClass(name)
        if raw is None:
            return None
        return self._class_for(raw)

    def derived_from(self, *bases: "str | Class") -> Iterator["Record"]:
        names: list[str] = []
        for b in bases:
            if isinstance(b, Class):
                names.append(b.NAME)
            elif isinstance(b, str):
                names.append(b)
            else:
                raise TypeError(
                    f"derived_from expects str or Class, got {type(b).__name__}"
                )
        if not names:
            return
        # The binding aborts the process on unknown class names; pre-check.
        for n in names:
            if self._raw.getClass(n) is None:
                return
        if len(names) == 1:
            raws = self._raw.getAllDerivedDefinitions(names[0])
        else:
            raws = self._raw.getAllDerivedDefinitions(*names)
        for raw in raws:
            yield self._record_for(raw)

    def __getattr__(self, name: str) -> Any:
        # __getattr__ only fires after normal lookup misses, so methods like
        # `parse`, `get`, `defs` still take precedence. A def or class named
        # the same as a method is reachable via .get() / .get_class().
        if name.startswith("_"):
            raise AttributeError(name)
        rec = self._raw.getDef(name)
        if rec is not None:
            return self._record_for(rec)
        cls = self._raw.getClass(name)
        if cls is not None:
            return self._class_for(cls)
        raise AttributeError(name)

    def __dir__(self) -> list[str]:
        names = list(super().__dir__())
        for n in self._raw.getDefs().keys():
            if n.isidentifier() and not keyword.iskeyword(n):
                names.append(n)
        for n in self._raw.getClasses().keys():
            if n.isidentifier() and not keyword.iskeyword(n):
                names.append(n)
        return names

    def _record_for(self, raw: Any) -> "Record":
        name = raw.getName()
        rec = self._records.get(name)
        if rec is None:
            rec = Record(raw, self)
            self._records[name] = rec
        return rec

    def _class_for(self, raw: Any) -> "Class":
        name = raw.getName()
        cls = self._classes.get(name)
        if cls is None:
            cls = Class(raw, self)
            self._classes[name] = cls
        return cls

    def __repr__(self) -> str:
        return f"RecordKeeper(defs={len(self)})"


class Record:
    """A `def` from the parsed RecordKeeper."""

    __slots__ = ("_raw", "_keeper", "_field_cache", "_field_names")

    def __init__(self, raw: Any, keeper: RecordKeeper) -> None:
        self._raw = raw
        self._keeper = keeper
        self._field_cache: dict[str, Any] = {}
        self._field_names: tuple[str, ...] | None = None

    @property
    def NAME(self) -> str:
        return self._raw.getName()

    @property
    def bases(self) -> tuple["Class", ...]:
        return tuple(
            self._keeper._class_for(r) for r, _ in self._raw.getSuperClasses()
        )

    @property
    def fields(self) -> Mapping[str, Any]:
        for name in self._field_keys():
            if name not in self._field_cache:
                self._field_cache[name] = self._compute(name)
        return MappingProxyType(self._field_cache)

    def _field_keys(self) -> tuple[str, ...]:
        if self._field_names is None:
            self._field_names = tuple(
                v.getName()
                for v in self._raw.getValues()
                if not v.isTemplateArg()
            )
        return self._field_names

    def _compute(self, name: str) -> Any:
        # getValueInit() crashes on unknown fields in LLVM 17.0.6;
        # check with getValue() first.
        rv = self._raw.getValue(name)
        if rv is None:
            raise KeyError(name)
        return _convert.init_to_value(rv.getValue(), self._keeper)

    def is_a(self, base: "str | Class") -> bool:
        if isinstance(base, Class):
            base = base.NAME
        if not isinstance(base, str):
            raise TypeError(
                f"is_a expects str or Class, got {type(base).__name__}"
            )
        return self._raw.isSubClassOf(base)

    def cast(self, cls: type[_RecordT]) -> _RecordT:
        # Runtime no-op; the generic signature lets type checkers narrow the
        # returned Record to a user-declared subclass produced by stubgen.
        return self  # type: ignore[return-value]

    def to_dict(self) -> dict[str, Any]:
        return dict(self.fields)

    def __getattr__(self, name: str) -> Any:
        if name.startswith("_"):
            raise AttributeError(name)
        try:
            return self[name]
        except KeyError:
            raise AttributeError(name) from None

    def __getitem__(self, name: str) -> Any:
        if name in self._field_cache:
            return self._field_cache[name]
        v = self._compute(name)
        self._field_cache[name] = v
        return v

    def __contains__(self, name: str) -> bool:
        return self._raw.getValue(name) is not None

    def __repr__(self) -> str:
        return f"Record({self.NAME!r})"


class Class:
    """A `class` from the parsed RecordKeeper."""

    __slots__ = ("_raw", "_keeper", "_template", "_fields")

    def __init__(self, raw: Any, keeper: RecordKeeper) -> None:
        self._raw = raw
        self._keeper = keeper
        self._template: dict[str, Any] | None = None
        self._fields: dict[str, Any] | None = None

    @property
    def NAME(self) -> str:
        return self._raw.getName()

    @property
    def template_args(self) -> Mapping[str, Any]:
        if self._template is None:
            cache: dict[str, Any] = {}
            for arg_init in self._raw.getTemplateArgs():
                full = arg_init.getAsUnquotedString()
                rv = self._raw.getValue(full)
                short = full.rsplit(":", 1)[-1]
                if rv is not None:
                    cache[short] = _convert.rectype_to_type(
                        rv.getType(), self._keeper
                    )
            self._template = cache
        return MappingProxyType(self._template)

    @property
    def fields(self) -> Mapping[str, Any]:
        if self._fields is None:
            cache: dict[str, Any] = {}
            for v in self._raw.getValues():
                if v.isTemplateArg():
                    continue
                cache[v.getName()] = _convert.rectype_to_type(
                    v.getType(), self._keeper
                )
            self._fields = cache
        return MappingProxyType(self._fields)

    @property
    def bases(self) -> tuple["Class", ...]:
        return tuple(
            self._keeper._class_for(r) for r, _ in self._raw.getSuperClasses()
        )

    def is_a(self, base: "str | Class") -> bool:
        if isinstance(base, Class):
            base = base.NAME
        if not isinstance(base, str):
            raise TypeError(
                f"is_a expects str or Class, got {type(base).__name__}"
            )
        return self._raw.isSubClassOf(base)

    def __repr__(self) -> str:
        return f"Class({self.NAME!r})"
