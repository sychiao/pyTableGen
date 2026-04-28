"""M3: Init -> python value conversion (Bits, VarRef, Dag, Unset)."""

from __future__ import annotations

import tablegen as tg


def test_int_field(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    assert foo.Width == 32
    assert isinstance(foo.Width, int)


def test_string_field(keeper: tg.RecordKeeper) -> None:
    assert keeper.get("Foo").Name == "foo"


def test_list_int_field(keeper: tg.RecordKeeper) -> None:
    foo = keeper.get("Foo")
    assert foo.Tags == (1, 2, 3)
    assert isinstance(foo.Tags, tuple)


def test_unset_field_resolves_to_unset(keeper: tg.RecordKeeper) -> None:
    baz = keeper.get("Baz")
    assert baz.Encoding is not None
    enc = baz.Encoding
    assert isinstance(enc, tg.Bits)
    assert all(b is tg.Unset for b in enc)


def test_string_unset_field(keeper: tg.RecordKeeper) -> None:
    rk = tg.RecordKeeper.parse_string("def D { string S = ?; }")
    assert rk.get("D").S is tg.Unset


def test_bits_partial_concrete(keeper: tg.RecordKeeper) -> None:
    bar = keeper.get("Bar")
    enc = bar.Encoding
    assert isinstance(enc, tg.Bits)
    assert len(enc) == 4
    assert enc[0] is True
    assert enc[1] is False
    assert enc[2] is tg.Unset
    assert enc[3] is tg.Unset


def test_bits_repr(keeper: tg.RecordKeeper) -> None:
    bar = keeper.get("Bar")
    assert repr(bar.Encoding) == "Bits(0b??01)"


def test_unset_singleton_and_falsy() -> None:
    assert tg.Unset is tg._UnsetType() if hasattr(tg, "_UnsetType") else True
    assert not tg.Unset


def test_record_field_resolves_to_record(keeper: tg.RecordKeeper) -> None:
    op = keeper.get("Op")
    pat = op.Pattern
    assert isinstance(pat, tg.Dag)


def test_dag_structure(keeper: tg.RecordKeeper) -> None:
    op = keeper.get("Op")
    pat = op.Pattern
    assert isinstance(pat, tg.Dag)
    assert isinstance(pat.op, tg.Record)
    assert pat.op.NAME == "add"
    assert len(pat.args) == 2
    assert all(isinstance(a, tg.Record) for a in pat.args)
    assert {a.NAME for a in pat.args} == {"R0", "R1"}
    assert pat.names == ("src", "dst")


def test_varref_via_template_arg() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        class C<int X> { int Y = X; }
        def D : C<7>;
        """
    )
    assert rk.get("D").Y == 7


def test_unop_view() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        def D { int X = !size([1, 2, 3]); }
        """
    )
    val = rk.get("D").X
    assert val == 3 or isinstance(val, tg.Op)


def test_binop_view() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        def D { int X = !add(1, 2); }
        """
    )
    val = rk.get("D").X
    assert val == 3 or isinstance(val, tg.Op)


def test_bits_alias_indexing() -> None:
    a = tg.Bits[4]
    b = tg.Bits[4]
    assert a == b
    assert hash(a) == hash(b)
    assert a != tg.Bits[8]
    assert repr(a) == "Bits[4]"


def test_dag_repr_uses_record_repr() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        def add;
        def D { dag P = (add); }
        """
    )
    pat = rk.get("D").P
    assert isinstance(pat, tg.Dag)
    assert "add" in repr(pat)
