import pytest
import tablegen.binding as tg


def test_instances(tmp_path):
    source = tmp_path / "types.td"
    source.write_text("""
class Leaf<string n, int i=3, bit b=1> {
  string Name = n;
  int Value = !add(i, 1);
  bit Enabled = b;
}
class Group<list<Leaf> members> { list<Leaf> Members = members; }
class Empty;
def Original : Leaf<"orig">;
""")
    rk = tg.parse(str(source))
    leaf = rk.getClass("Leaf")
    a = leaf("a", b=False)
    assert a.getValueAsInt("Value") == 4
    assert not a.getValueAsBit("Enabled")
    assert a.getValueAsString("Name") == "a"
    members = [a, leaf(n="b", i=5), rk.getDef("Original")]
    group = rk.getClass("Group")(members)
    members.clear()
    assert [v.getValueAsInt("Value") for v in group.getValueAsListOfDefs("Members")] == [4, 6, 4]
    assert rk.getClass("Empty")().isSubClassOf("Empty")
    assert list(rk.getDefs()) == ["Original"]
    assert [name for name, _ in a._construction()[1]] == ["n", "b"]
    for call in (lambda: leaf(), lambda: leaf("a", n="b"), lambda: leaf(123),
                 lambda: leaf("a", bad=True), lambda: leaf("a", 1, True, 2),
                 lambda: a(), lambda: rk.getClass("Group")([group])):
        with pytest.raises(TypeError):
            call()
    with pytest.raises(ValueError, match="Foreign"):
        tg.parse(str(source)).getClass("Group")([a])
    del rk, leaf
    assert group.getValueAsListOfDefs("Members")[0].getValueAsString("Name") == "a"
