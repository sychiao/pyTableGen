"""M2: RecTy -> python type annotation."""

from __future__ import annotations

import tablegen as tg


def test_int_recty_to_int(keeper: tg.RecordKeeper) -> None:
    assert keeper.get_class("Base").fields["Width"] is int


def test_string_recty_to_str(keeper: tg.RecordKeeper) -> None:
    assert keeper.get_class("Base").fields["Name"] is str


def test_bits_recty_to_alias(keeper: tg.RecordKeeper) -> None:
    derived = keeper.get_class("Derived")
    assert derived.fields["Encoding"] == tg.Bits[4]


def test_list_recty_parameterized(keeper: tg.RecordKeeper) -> None:
    assert keeper.get_class("Base").fields["Tags"] == list[int]


def test_record_recty_to_class(keeper: tg.RecordKeeper) -> None:
    reg_cls = keeper.get_class("Reg")
    aliases_t = reg_cls.fields["Aliases"]
    assert aliases_t == list[reg_cls]


def test_bit_recty_to_bool() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        class C { bit B = ?; }
        """
    )
    assert rk.get_class("C").fields["B"] is bool


def test_dag_recty_to_dag() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        def ops;
        class C { dag P = (ops); }
        """
    )
    assert rk.get_class("C").fields["P"] is tg.Dag
