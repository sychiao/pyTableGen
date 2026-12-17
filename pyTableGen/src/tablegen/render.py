"""Render detached definitions from the original constructor arguments."""

import re
from . import binding as tg


def identifier(name):
    if not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", name) or name in {
        "assert",
        "bit",
        "bits",
        "class",
        "code",
        "dag",
        "def",
        "defm",
        "defset",
        "defvar",
        "dump",
        "else",
        "false",
        "field",
        "foreach",
        "if",
        "in",
        "include",
        "int",
        "let",
        "list",
        "multiclass",
        "string",
        "then",
        "true",
    }:
        raise ValueError(f"Invalid TableGen identifier {name!r}")
    return name


def quote(text):
    if any(c in text for c in "\r\0"):
        raise ValueError("Unsupported control character in TableGen string")
    escaped = text.replace("\\", "\\\\").replace('"', '\\"')
    return '"' + escaped.replace("\n", "\\n").replace("\t", "\\t") + '"'


def original_name(record):
    if record._construction() or record.isAnonymous():
        raise ValueError("Reference requires a named definition")
    return identifier(record.getName())


def _value(value, resolve):
    if isinstance(value, tg.DefInit):
        return resolve(value.getDef())
    if isinstance(value, tg.StringInit):
        text = value.getValue()
        if value.hasCodeFormat():
            if "}]" in text:
                raise ValueError("Embedded code terminator")
            return "[{" + text + "}]"
        return quote(text)
    if isinstance(value, tg.ListInit):
        return "[" + ", ".join(_value(v, resolve) for v in value.getValues()) + "]"
    if isinstance(value, tg.DagInit):
        op = _value(value.getOperator(), resolve)
        if value.getNameStr():
            op += ":$" + identifier(value.getNameStr())
        args = []
        for i, arg in enumerate(value.getArgs()):
            label = value.getArgNameStr(i)
            args.append(
                _value(arg, resolve) + (":$" + identifier(label) if label else "")
            )
        return "(" + op + (" " if args else "") + ", ".join(args) + ")"
    if isinstance(value, (tg.IntInit, tg.BitInit, tg.BitsInit, tg.UnsetInit)):
        if not value.isConcrete():
            raise ValueError("Unresolved template value")
        return value.getAsString()
    raise TypeError(f"Unsupported initializer {type(value).__name__}")


def render(name: str, record: tg.Record, *, resolve=original_name) -> str:
    """Return one TableGen def. Use an Emitter for generated dependencies."""
    info = record._construction()
    if info is None:
        raise TypeError("Expected a generated record")
    proto, supplied = info
    params = [
        p.getAsUnquotedString().rsplit(":", 1)[-1] for p in proto.getTemplateArgs()
    ]
    args = []
    for index, (key, value) in enumerate(supplied):
        prefix = "" if params[index] == key else identifier(key) + " = "
        args.append(prefix + _value(value, resolve))
    suffix = "<" + ", ".join(args) + ">" if args else ""
    return f"def {identifier(name)} : {identifier(proto.getName())}{suffix};"
