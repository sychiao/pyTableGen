import ast
import importlib
import sys

from tablegen import binding as tg
from tablegen.generate import generate


def test_native_module(tmp_path, monkeypatch):
    source = tmp_path / "RegisterClass.td"
    source.write_text("""
class Base;
class Register<string n, int id=0> : Base { string Name = n; int ID = id; }
class Group<list<Register> regs> { list<Register> Members = regs; }
""")
    generate(source, tmp_path / "RegisterClass.py")
    monkeypatch.syspath_prepend(str(tmp_path))
    try:
        R = importlib.import_module("RegisterClass")
        r = R.Register("r0", id=3)
        assert isinstance(r, R.Register) and isinstance(r, R.Base)
        assert isinstance(r, tg.Record)
        assert (r.Name, r.ID) == ("r0", 3)
        assert R.Group([r]).Members[0].getValueAsString("Name") == "r0"
        stub = (tmp_path / "RegisterClass.pyi").read_text()
        ast.parse(stub)
        assert "n: str, id: int = ..." in stub
        assert "regs: list[Register]" in stub
        assert "def ID(self) -> int:" in stub
    finally:
        sys.modules.pop("RegisterClass", None)
