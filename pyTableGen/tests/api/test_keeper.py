"""M1+M2: RecordKeeper-side iteration, lookup, classes, derived_from."""

from __future__ import annotations

import tablegen as tg


def test_membership_and_get(keeper: tg.RecordKeeper) -> None:
    assert "Foo" in keeper
    assert "DoesNotExist" not in keeper
    assert keeper.get("Foo") is not None
    assert keeper.get("DoesNotExist") is None
    assert keeper.get("DoesNotExist", "fallback") == "fallback"


def test_iter_yields_def_names(keeper: tg.RecordKeeper) -> None:
    names = set(iter(keeper))
    assert {"Foo", "Bar", "Baz", "R0", "R1", "Op"}.issubset(names)


def test_len_matches_def_count(keeper: tg.RecordKeeper) -> None:
    assert len(keeper) == len(list(keeper))


def test_defs_yields_record_objects(keeper: tg.RecordKeeper) -> None:
    recs = list(keeper.defs())
    assert all(isinstance(r, tg.Record) for r in recs)
    assert {r.NAME for r in recs} == set(iter(keeper))


def test_classes_yields_class_objects(keeper: tg.RecordKeeper) -> None:
    classes = list(keeper.classes())
    assert all(isinstance(c, tg.Class) for c in classes)
    assert {"Base", "Derived", "Reg"}.issubset({c.NAME for c in classes})


def test_get_class_by_name(keeper: tg.RecordKeeper) -> None:
    base = keeper.get_class("Base")
    assert isinstance(base, tg.Class)
    assert base.NAME == "Base"
    assert keeper.get_class("Nope") is None


def test_record_cache_returns_same_object(keeper: tg.RecordKeeper) -> None:
    assert keeper.get("Foo") is keeper.get("Foo")


def test_class_cache_returns_same_object(keeper: tg.RecordKeeper) -> None:
    assert keeper.get_class("Base") is keeper.get_class("Base")


def test_derived_from_single_class(keeper: tg.RecordKeeper) -> None:
    names = {r.NAME for r in keeper.derived_from("Base")}
    assert {"Foo", "Bar", "Baz"}.issubset(names)


def test_derived_from_class_object(keeper: tg.RecordKeeper) -> None:
    base = keeper.get_class("Base")
    assert {r.NAME for r in keeper.derived_from(base)} == {
        r.NAME for r in keeper.derived_from("Base")
    }


def test_derived_from_intersection(keeper: tg.RecordKeeper) -> None:
    names = {r.NAME for r in keeper.derived_from("Base", "Derived")}
    assert names == {"Bar", "Baz"}


def test_derived_from_unknown_class(keeper: tg.RecordKeeper) -> None:
    assert list(keeper.derived_from("NotAClass")) == []
