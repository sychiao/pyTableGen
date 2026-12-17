"""Generate a Python module and a matching stub from a TableGen source."""

import argparse
import keyword
from pathlib import Path

from . import binding as tg


def _unwrap(value):
    if isinstance(value, (tg.IntInit, tg.BitInit, tg.StringInit)):
        return value.getValue()
    if isinstance(value, tg.ListInit):
        return [_unwrap(item) for item in value.getValues()]
    if isinstance(value, tg.DefInit):
        return value.getDef()
    return value


def _identifier(name):
    return (
        name.isidentifier() and not keyword.iskeyword(name) and not name.startswith("_")
    )


def _annotation(ty, classes, *, field=False):
    if isinstance(ty, tg.ListRecTy):
        element = _annotation(ty.getElementType(), classes, field=field)
        return (
            f"list[{element}]" if field else f"list[{element}] | tuple[{element}, ...]"
        )
    if isinstance(ty, tg.RecordRecTy):
        name = ty.getAsString()
        return name if not field and name in classes else "_tg.Record"
    if isinstance(ty, tg.BitsRecTy):
        return "_tg.BitsInit" if field else "int | _tg.BitsInit"
    return {"int": "int", "string": "str", "bit": "bool", "dag": "_tg.DagInit"}.get(
        ty.getAsString(), "_tg.Init"
    )


def generate(source, output, include_dirs=()):
    """Write a module that reopens the source on import, plus its .pyi file."""
    source = str(Path(source).resolve())
    paths = [str(Path(path).resolve()) for path in include_dirs]
    keeper = tg.parse(source, paths)
    classes = {k: v for k, v in keeper.getClasses().items() if _identifier(k)}
    code = [
        "import tablegen.binding as _tg",
        "from tablegen.generate import _unwrap",
        f"_rk = _tg.parse({source!r}, {paths!r})",
        "get_def = _rk.getDef",
    ]
    stub = [
        "from __future__ import annotations",
        "import tablegen.binding as _tg",
        "def get_def(name: str) -> _tg.Record | None: ...",
    ]
    emitted = set()

    def emit(name):
        if name in emitted:
            return
        proto = classes[name]
        parents = [
            p.getName() for p in proto.getDirectSuperClasses() if p.getName() in classes
        ]
        for parent in parents:
            emit(parent)
        emitted.add(name)
        header = f"\nclass {name}({', '.join(parents) or '_tg.Record'}):"
        code.extend(
            [
                header,
                "    def __init__(self, /, *args, **kwargs):",
                f"        _tg.Record.__init__(self, _rk.getClass({name!r}), *args, **kwargs)",
            ]
        )
        stub.append(header)
        params = []
        for arg in proto.getTemplateArgs():
            key = arg.getAsUnquotedString()
            val = proto.getValue(key)
            short = key.rsplit(":", 1)[-1]
            if not _identifier(short):
                params = ["*args: object", "**kwargs: object"]
                break
            default = " = ..." if val.getValue().isComplete() else ""
            params.append(f"{short}: {_annotation(val.getType(), classes)}{default}")
        signature = ", ".join(["self", "/", *params])
        stub.append(f"    def __init__({signature}) -> None: ...")
        for val in proto.getValues():
            key = val.getName()
            if val.isTemplateArg() or not _identifier(key) or hasattr(tg.Record, key):
                continue
            code.extend(
                [
                    "    @property",
                    f"    def {key}(self):",
                    f"        return _unwrap(self.getValueInit({key!r}))",
                ]
            )
            result = _annotation(val.getType(), classes, field=True)
            stub.extend(["    @property", f"    def {key}(self) -> {result}: ..."])

    for name in sorted(classes):
        emit(name)
    target = Path(output)
    target.parent.mkdir(parents=True, exist_ok=True)
    for suffix, lines in [(".py", code), (".pyi", stub)]:
        path = target.with_suffix(suffix)
        content = "\n".join(lines) + "\n"
        compile(content, str(path), "exec")
        path.write_text(content, encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source")
    parser.add_argument("-o", "--output", required=True)
    parser.add_argument("-I", action="append", default=[])
    options = parser.parse_args()
    generate(options.source, options.output, options.I)
