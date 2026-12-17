import pytest
import tablegen.binding as tg


@pytest.fixture
def keeper(tmp_path):
    p = tmp_path / "queries.td"
    p.write_text("""class Base;
class Mid : Base;
def A : Mid;
defvar answer = 42;
def B : Mid {
  int n = answer;
  bit b = 1;
  bit unknown = ?;
  Base ref = A;
  Base opt = ?;
  string label = "hi";
  list<Base> refs = [A];
  list<int> nums = [1,2];
  list<string> strs = ["a","b"];
  dag expr = (A 1);
}
""")
    return tg.parse(str(p), macros=["FEATURE"])


def test_getters(keeper):
    r = keeper.getDef("B")
    assert r.getValueAsInt("n") == 42
    assert r.getValueAsBit("b") and r.getValueAsBitOrUnset("b")
    assert r.getValueAsBitOrUnset("unknown") is None
    assert r.getValueAsDef("ref").getName() == "A"
    assert r.getValueAsOptionalDef("opt") is None
    assert r.getValueAsOptionalString("label") == "hi"
    assert r.getValueAsOptionalString("missing") is None
    assert r.getValueAsListOfDefs("refs")[0].getName() == "A"
    assert r.getValueAsListOfInts("nums") == [1, 2]
    assert r.getValueAsListOfStrings("strs") == ["a", "b"]
    assert r.getValueAsDag("expr").getNumArgs() == 1
    with pytest.raises(TypeError):
        r.getValueAsListOfInts("strs")
    with pytest.raises(KeyError):
        r.getValueAsBit("missing")


def test_globals_and_locations(keeper):
    assert keeper.getGlobal("answer").getValue() == 42
    assert keeper.getGlobals()["answer"].getValue() == 42
    assert keeper.getGlobal("none") is None
    assert not keeper.getAllDerivedDefinitionsIfDefined("none")
    r = keeper.getDef("B")
    assert [c.getName() for c in r.getDirectSuperClasses()] == ["Mid"]
    assert not r.hasDirectSuperClass(keeper.getClass("Base"))
    assert r.hasDirectSuperClass(keeper.getClass("Mid"))
    loc = r.getValue("n").getLoc()
    assert loc.filename.endswith("queries.td") and loc.line == 6 and loc.column > 0
    assert not r.getAssertions() and not r.getDumps()
