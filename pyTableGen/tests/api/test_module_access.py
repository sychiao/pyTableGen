"""M7: RecordKeeper attribute access."""

from __future__ import annotations

import pytest

import tablegen as tg


def test_def_via_attribute(keeper: tg.RecordKeeper) -> None:
    foo = keeper.Foo
    assert isinstance(foo, tg.Record)
    assert foo.NAME == "Foo"
    assert foo is keeper.get("Foo")


def test_class_via_attribute(keeper: tg.RecordKeeper) -> None:
    base = keeper.Base
    assert isinstance(base, tg.Class)
    assert base.NAME == "Base"
    assert base is keeper.get_class("Base")


def test_missing_raises_attrerror(keeper: tg.RecordKeeper) -> None:
    with pytest.raises(AttributeError):
        keeper.DoesNotExist


def test_underscore_attrs_are_not_records(keeper: tg.RecordKeeper) -> None:
    # Internals like `_records` should never be hijacked by the def lookup.
    with pytest.raises(AttributeError):
        keeper.__missing__


def test_methods_take_precedence(keeper: tg.RecordKeeper) -> None:
    # rk.get is the method, not whatever def would be named "get"
    assert callable(keeper.get)
    assert callable(keeper.defs)
    assert callable(keeper.classes)


def test_dir_contains_def_and_class_names(keeper: tg.RecordKeeper) -> None:
    listing = set(dir(keeper))
    assert "Foo" in listing
    assert "Bar" in listing
    assert "Baz" in listing
    assert "Base" in listing
    assert "Derived" in listing
    # And ordinary methods are still listed
    assert "get" in listing
    assert "defs" in listing


def test_attribute_access_uses_cache(keeper: tg.RecordKeeper) -> None:
    a = keeper.Foo
    b = keeper.Foo
    c = keeper.get("Foo")
    assert a is b is c


def test_riscv_style_module_access() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        class RegisterClass<int sz> { int Size = sz; }
        def GPR : RegisterClass<32>;
        """
    )
    assert rk.GPR.NAME == "GPR"
    assert rk.GPR.Size == 32
    assert rk.GPR.is_a("RegisterClass")
    assert rk.RegisterClass.NAME == "RegisterClass"
