"""M1+M2: Record-side surface — NAME, fields, attribute/subscript, is_a, bases."""

from __future__ import annotations

import pytest

import tablegen as tg


def test_record_name(keeper: tg.RecordKeeper) -> None:
    assert keeper.get("Foo").NAME == "Foo"


def test_record_repr(keeper: tg.RecordKeeper) -> None:
    assert repr(keeper.get("Foo")) == "Record('Foo')"


def test_attribute_access(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    assert foo.Name == "foo"
    assert foo.Width == 32
    assert foo.Tags == (1, 2, 3)


def test_subscript_access(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    assert foo["Name"] == "foo"
    assert foo["Width"] == 32


def test_subscript_missing_raises_keyerror(keeper: tg.RecordKeeper) -> None:
    with pytest.raises(KeyError):
        keeper.get("Foo")["DoesNotExist"]


def test_attribute_missing_raises_attrerror(keeper: tg.RecordKeeper) -> None:
    with pytest.raises(AttributeError):
        keeper.get("Foo").DoesNotExist


def test_field_contains(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    assert "Name" in foo
    assert "DoesNotExist" not in foo


def test_fields_mapping_excludes_template_args(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    assert "W" not in foo.fields
    assert {"Width", "Name", "Tags"} <= set(foo.fields)


def test_fields_mapping_is_proxy(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    fields = foo.fields
    with pytest.raises(TypeError):
        fields["Width"] = 999  # type: ignore[index]


def test_to_dict(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    d = foo.to_dict()
    assert d["Name"] == "foo"
    assert d["Width"] == 32


def test_bases_returns_class_tuple(keeper: tg.RecordKeeper) -> None:
    bar = keeper.get("Bar")
    base_names = {b.NAME for b in bar.bases}
    assert "Derived" in base_names
    assert "Base" in base_names


def test_is_a_with_string(keeper: tg.RecordKeeper) -> None:
    bar = keeper.get("Bar")
    assert bar.is_a("Base")
    assert bar.is_a("Derived")
    assert not bar.is_a("Reg")


def test_is_a_with_class_object(keeper: tg.RecordKeeper) -> None:
    bar = keeper.get("Bar")
    base = keeper.get_class("Base")
    assert bar.is_a(base)


def test_is_a_rejects_non_class_non_string(keeper: tg.RecordKeeper) -> None:
    with pytest.raises(TypeError):
        keeper.get("Bar").is_a(123)  # type: ignore[arg-type]


def test_cast_is_runtime_noop(keeper: tg.RecordKeeper) -> None:
    bar = keeper.get("Bar")
    assert bar.cast(tg.Class) is bar


def test_def_referencing_other_def_resolves_to_record(
    keeper: tg.RecordKeeper,
) -> None:
    r1 = keeper.get("R1")
    aliases = r1.Aliases
    assert isinstance(aliases, tuple)
    assert len(aliases) == 1
    assert isinstance(aliases[0], tg.Record)
    assert aliases[0].NAME == "R0"
