import tablegen.binding as tg


def test_macro_and_multilevel_inheritance(tmp_path):
    source = tmp_path / "conditional.td"
    source.write_text("""class Base;
class Mid : Base;
#ifdef FEATURE
def Enabled : Mid;
#else
def Disabled : Mid;
#endif
""")
    for macros, name in [([], "Disabled"), (["FEATURE"], "Enabled")]:
        keeper = tg.ParseTableGen(str(source), [], macros)
        record = keeper.getDef(name)
        assert [r.getName() for r, _ in record.getSuperClasses()] == ["Base", "Mid"]
        assert record.isSubClassOf("Base")


def test_template_inherits_prototype(tmp_path):
    source = tmp_path / "instance.td"
    source.write_text("class Base; class Box<int n> : Base { int value = !add(n,3); }")
    keeper = tg.ParseTableGen(str(source))
    box = keeper.ConstructRecord(keeper.getClass("Box"), {"n": tg.IntInit.get(keeper, 4)})
    assert box.isSubClassOf("Box")
    assert box.isSubClassOf("Base")
    assert box.getValueInit("value").getValue() == 7
