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

    def include(self, filename):
        self._entries.append("include " + quote(str(filename)))

    def add(self, name: str, record: _R) -> _R:
        self._symbols.register(name, record)
        self._entries.append((name, record))
        return record

    def render(self) -> str:
        symbols = _Symbols()
        lines = []
        for entry in self._entries:
            lines.append(entry if isinstance(entry, str) else symbols.register(*entry))
        return "".join(line + "\n" for line in lines)

    def write(self, filename=None):
        target = Path(filename) if filename is not None else self._filename
        if target is None:
            raise ValueError("Missing output filename")
        content = self.render()
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(content, encoding="utf-8")
