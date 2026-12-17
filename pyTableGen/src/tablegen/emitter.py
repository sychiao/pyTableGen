"""Ordered TableGen emission with explicit registration of dependencies."""

from pathlib import Path
from typing import TypeVar

from . import binding as tg
from .render import identifier, original_name, quote, render

_R = TypeVar("_R", bound=tg.Record)


class _Symbols:
    def __init__(self):
        self.keeper = None
        self.names = {}
        self.used = set()

    def reference(self, record):
        if record._construction() is None:
            return original_name(record)
        if record.getRecords() is not self.keeper or record.getID() not in self.names:
            raise ValueError(
                "Unregistered record. Call emitter.add() on its dependency first"
            )
        return self.names[record.getID()]

    def register(self, name, record):
        identifier(name)
        keeper = record.getRecords()
        if self.keeper is not None and keeper is not self.keeper:
            raise ValueError("Records belong to different RecordKeepers")
        if (
            name in self.used
            or keeper.getGlobal(name) is not None
            or keeper.getClass(name) is not None
        ):
            raise ValueError(f"Duplicate definition {name}")
        if record.getID() in self.names:
            raise ValueError("Record already registered")
        # Validate recursively before publishing the name. Failed additions are retryable.
        line = render(name, record, resolve=self.reference)
        self.keeper = keeper
        self.names[record.getID()] = name
        self.used.add(name)
        return line


class Emitter:
    def __init__(self, filename=None):
        self._filename = Path(filename) if filename is not None else None
        self._symbols = _Symbols()
        self._entries = []
        self._root = self
        self._paths = set()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        return False

    def subfile(self, filename) -> "Emitter":
        """Reserve an include here. Paths are relative to the root output directory."""
        path = Path(filename)
        if path.is_absolute() or not path.name or ".." in path.parts:
            raise ValueError(f"Invalid subfile path {path}")
        if path in self._root._paths:
            raise ValueError(f"Duplicate subfile {path}")
        self._root._paths.add(path)
        child = Emitter(path)
        child._root = self._root
        child._symbols = self._symbols
        self._entries.append(child)
        return child

    def include(self, filename):
        self._entries.append("include " + quote(str(filename)))

    def add(self, name: str, record: _R) -> _R:
        self._symbols.register(name, record)
        self._entries.append((name, record))
        return record

    def _collect(self, symbols, files):
        # Replay in TableGen's lexical order, which can differ from add() order.
        lines = []
        for entry in self._entries:
            if isinstance(entry, Emitter):
                lines.append("include " + quote(entry._filename.as_posix()))
                entry._collect(symbols, files)
            elif isinstance(entry, str):
                lines.append(entry)
            else:
                lines.append(symbols.register(*entry))
        files[self] = "".join(line + "\n" for line in lines)

    def render(self) -> str:
        files = {}
        self._root._collect(_Symbols(), files)
        return files[self]

    def write(self, filename=None):
        if self is not self._root:
            raise ValueError("Call write() on the root emitter")
        target = Path(filename) if filename is not None else self._filename
        if target is None:
            raise ValueError("Missing output filename")
        files = {}
        self._collect(_Symbols(), files)
        outputs = {}
        base = target.parent.resolve()
        for emitter, text in files.items():
            path = target if emitter is self else base / emitter._filename
            resolved = path.resolve()
            if (
                not resolved.is_relative_to(base)
                or resolved in outputs
                or resolved == base
            ):
                raise ValueError(f"Invalid or duplicate output path {path}")
            outputs[resolved] = text
        for path, text in outputs.items():
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
