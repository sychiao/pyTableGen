"""M1: parse / parse_string / include dirs / defines."""

from __future__ import annotations

import pathlib
import textwrap

import pytest

import tablegen as tg


def test_parse_returns_keeper(sample_td: pathlib.Path) -> None:
    rk = tg.RecordKeeper.parse(sample_td)
    assert isinstance(rk, tg.RecordKeeper)
    assert pathlib.Path(rk.input_filename) == sample_td


def test_parse_string_returns_keeper() -> None:
    rk = tg.RecordKeeper.parse_string(
        'class B { string S = "hello"; } def D : B;'
    )
    assert "D" in rk
    assert rk.get("D").S == "hello"


def test_parse_include_dirs(tmp_path: pathlib.Path) -> None:
    inc = tmp_path / "inc"
    inc.mkdir()
    (inc / "common.td").write_text(
        'class B { string S = "from-inc"; }\n', encoding="utf-8"
    )
    main = tmp_path / "main.td"
    main.write_text('include "common.td"\ndef D : B;\n', encoding="utf-8")

    rk = tg.RecordKeeper.parse(main, include_dirs=[str(inc)])
    assert rk.get("D").S == "from-inc"


def test_parse_defines_macro() -> None:
    src = textwrap.dedent(
        """
        #ifdef WIDE
        def D { int W = 64; }
        #else
        def D { int W = 32; }
        #endif
        """
    )
    narrow = tg.RecordKeeper.parse_string(src)
    wide = tg.RecordKeeper.parse_string(src, defines=["WIDE"])
    assert narrow.get("D").W == 32
    assert wide.get("D").W == 64


def test_parse_missing_file_raises(tmp_path: pathlib.Path) -> None:
    missing = tmp_path / "no-such.td"
    with pytest.raises(RuntimeError):
        tg.RecordKeeper.parse(missing)
