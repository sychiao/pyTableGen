from tablegen import binding as tg, render


def test_roundtrip(tmp_path):
    source = tmp_path / "input.td"
    base = """
class T<string s, int n=3, bit flag=1> {
  string Name=s; int Value=n; bit Enabled=flag;
}
def Orig : T<"original">;
class Group<list<T> items> { list<T> Members=items; }
"""
    source.write_text(base)
    rk = tg.parse(str(source))
    text = 'a"b\\c\n\t'
    leaf = rk.getClass("T")(text, flag=False)
    group = rk.getClass("Group")([rk.getDef("Orig")])
    source.write_text(base + render("A", leaf) + "\n" + render("B", group))
    result = tg.parse(str(source))
    a = result.getDef("A")
    assert a.getValueAsString("Name") == text
    assert a.getValueAsInt("Value") == 3
    assert not a.getValueAsBit("Enabled")
    assert result.getDef("B").getValueAsListOfDefs("Members")[0].getName() == "Orig"
