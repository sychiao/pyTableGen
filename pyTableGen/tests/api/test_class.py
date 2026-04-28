"""M2: Class-side surface — template_args, fields, bases, is_a."""

from __future__ import annotations

import tablegen as tg


def test_class_name(keeper: tg.RecordKeeper) -> None:
    assert keeper.get_class("Base").NAME == "Base"


def test_class_repr(keeper: tg.RecordKeeper) -> None:
    assert repr(keeper.get_class("Base")) == "Class('Base')"


def test_template_args_types(keeper: tg.RecordKeeper) -> None:
    base = keeper.get_class("Base")
    assert dict(base.template_args) == {"W": int}

    derived = keeper.get_class("Derived")
    assert dict(derived.template_args) == {"W": int, "N": str}


def test_class_fields_excludes_template_args(keeper: tg.RecordKeeper) -> None:
    base = keeper.get_class("Base")
    fs = base.fields
    assert "W" not in fs
    assert fs["Width"] is int
    assert fs["Name"] is str
    assert fs["Tags"] == list[int]


def test_class_field_record_typed(keeper: tg.RecordKeeper) -> None:
    reg = keeper.get_class("Reg")
    aliases_t = reg.fields["Aliases"]
    assert aliases_t == list[keeper.get_class("Reg")]


def test_class_bits_field_type(keeper: tg.RecordKeeper) -> None:
    derived = keeper.get_class("Derived")
    enc = derived.fields["Encoding"]
    assert enc == tg.Bits[4]


def test_class_bases(keeper: tg.RecordKeeper) -> None:
    derived = keeper.get_class("Derived")
    assert {b.NAME for b in derived.bases} == {"Base"}


def test_class_is_a(keeper: tg.RecordKeeper) -> None:
    derived = keeper.get_class("Derived")
    assert derived.is_a("Base")
    assert not derived.is_a("Reg")
