import gc
import weakref

import pytest
import tablegen.binding as tg


@pytest.fixture
def source(tmp_path):
    path = tmp_path / "lifetime.td"
    path.write_text("""class Base;
class Box<int n> : Base {
  int value = !add(n, 3);
  bits<4> encoding = 5;
  list<int> items = [1,2];
}
def X : Box<4>;
""")
    return str(path)


def test_escaped_children_and_buffers(source):
    record = tg.ParseTableGen(source).getDefs()["X"]
    field = record.getValue("encoding")
    loc = record.getFieldLoc("value")
    bit = field.getValue().getBit(0)
    element = record.getValueAsListInit("items").getValues()[1]
    base = record.getSuperClasses()[0][0]
    ty = field.getType()
    del field, record
    gc.collect()
    assert "value" in loc.getPointer()
    assert bit.getValue()
    assert element.getValue() == 2
    assert base.getName() == "Base"
    assert ty.getNumBits() == 4
    assert ty.getRecordKeeper().getDef("X").getName() == "X"


def test_location_owns_source_without_record(source):
    loc = tg.ParseTableGen(source).getDef("X").getLoc()[0]
    gc.collect()
    assert "X" in loc.getPointer()


def test_detached_instance(source):
    keeper = tg.ParseTableGen(source)
    box = keeper.ConstructRecord(keeper.getClass("Box"), {"n": tg.IntInit.get(keeper, 8)})
    assert keeper.getDef(box.getName()) is None
    assert list(keeper.getDefs()) == ["X"]
    nested = box.getDefInit()
    del keeper, box
    gc.collect()
    assert nested.getDef().getValueInit("value").getValue() == 11


def test_foreign_arguments_and_bounds(source):
    a, b = tg.ParseTableGen(source), tg.ParseTableGen(source)
    with pytest.raises(ValueError):
        a.ConstructRecord(a.getClass("Box"), {"n": tg.IntInit.get(b, 8)})
    with pytest.raises(ValueError):
        a.ConstructRecord(b.getClass("Box"), {})
    record = a.getDef("X")
    with pytest.raises(IndexError):
        record.getValueAsBitsInit("encoding").getBit(4)
    with pytest.raises(IndexError):
        record.getValueAsListInit("items").getElement(2)
    with pytest.raises(KeyError):
        record.getValueInit("missing")
    with pytest.raises(TypeError):
        record.getValueAsString("value")


def test_callback_cycle_and_escaped_record(source):
    def expand():
        theory = tg.SetTheory()
        def Box(st, record):
            assert st is theory
            return [record]
        theory.addExpander(Box)
        return weakref.ref(theory), theory.expand(tg.ParseTableGen(source).getDef("X"))[0]

    ref, record = expand()
    gc.collect()
    assert ref() is None
    assert record.getName() == "X"


def test_read_only_snapshots(source):
    keeper = tg.ParseTableGen(source)
    records = keeper.getAllDerivedDefinitions("Box")
    fields = records[-1].getValues()
    assert [f.getName() for f in fields[::-1]] == ["items", "encoding", "value"]
    assert not hasattr(records, "clear")
    assert not hasattr(keeper.getDefs(), "__delitem__")


def test_expander_cannot_replace_itself(source):
    def Box(st, record):
        with pytest.raises(ValueError):
            st.addExpander(Box)
        with pytest.raises(ValueError):
            st.addFieldExpander("Box", "items")
        return [record]

    st = tg.SetTheory()
    st.addExpander(Box)
    result = st.expand(tg.ParseTableGen(source).getDef("X"))
    assert result[0].getName() == "X"


def test_repeated_parse_and_error_paths(source):
    for _ in range(30):
        record = tg.ParseTableGen(source).getDef("X")
        assert record.getValueAsBitsInit("encoding").getBit(2).getValue()
        assert tg.ParseTableGen(source + ".missing") is None
        with pytest.raises(ValueError):
            tg.ParseTableGen(source, [], ["BAD\ndef Injected;"])
