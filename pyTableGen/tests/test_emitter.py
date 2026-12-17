import pytest

from tablegen import Emitter, binding as tg


@pytest.fixture
def types(tmp_path):
    source = tmp_path / "Base.td"
    source.write_text("""
class Register<string n> { string Name = n; }
class Group<list<Register> regs> { list<Register> Members = regs; }
def Orig : Register<"orig">;
""")
    return tg.parse(str(source))


def test_registration(types, tmp_path):
    out = tmp_path / "Root.td"
    td = Emitter(out)
    td.include("Base.td")
    reg = types.getClass("Register")
    x = reg("x")
    group = types.getClass("Group")([x, types.getDef("Orig")])
    Emitter().add("Foreign", x)
    with pytest.raises(ValueError, match="Unregistered"):
        td.add("G", group)
    assert td.add("X", x) is x
    td.add("G", group)
    with pytest.raises(ValueError, match="already"):
        td.add("Y", x)
    for name in ["X", "Orig", "Register"]:
        with pytest.raises(ValueError, match="Duplicate"):
            td.add(name, reg("y"))
    assert "def G : Group<[X, Orig]>;" in td.render()
    td.write()
    result = tg.parse(str(out), [str(tmp_path)])
    assert result.getDef("G").getValueAsListOfDefs("Members")[0].getName() == "X"
    assert types.getDef("X") is None
