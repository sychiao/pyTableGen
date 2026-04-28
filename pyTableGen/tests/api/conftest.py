"""Shared fixtures for the friendly-API test suite."""

from __future__ import annotations

import pathlib
import textwrap

import pytest

import tablegen as tg


SAMPLE_TD = textwrap.dedent(
    """
    class Base<int W> {
      int Width = W;
      string Name = ?;
      list<int> Tags = [];
    }

    class Derived<int W, string N> : Base<W> {
      let Name = N;
      bits<4> Encoding = ?;
    }

    def Foo : Base<32> {
      let Name = "foo";
      let Tags = [1, 2, 3];
    }

    def Bar : Derived<16, "bar"> {
      let Encoding{0} = 1;
      let Encoding{1} = 0;
    }

    def Baz : Derived<8, "baz">;

    class Reg<string N> {
      string AsmName = N;
      list<Reg> Aliases = [];
    }

    def R0 : Reg<"r0">;
    def R1 : Reg<"r1"> { let Aliases = [R0]; }

    def add;

    def Op : Reg<"op"> {
      dag Pattern = (add R0:$src, R1:$dst);
    }
    """
).strip()


@pytest.fixture(scope="session")
def sample_td(tmp_path_factory: pytest.TempPathFactory) -> pathlib.Path:
    p = tmp_path_factory.mktemp("td") / "sample.td"
    p.write_text(SAMPLE_TD, encoding="utf-8")
    return p


@pytest.fixture(scope="session")
def keeper(sample_td: pathlib.Path) -> tg.RecordKeeper:
    return tg.RecordKeeper.parse(sample_td)
