from __future__ import annotations

import pathlib

import pytest
import tablegen.binding as binding


def _write_binding_fixture(path: pathlib.Path) -> pathlib.Path:
    td_path = path / "binding_cov_fixture.td"
    td_path.write_text(
        "\n".join(
            [
                "class Base;",
                "class Base { int baseField = 42; }",
                "def xA : Base;",
                "",
                'class Inst<int x, string tag = "Tag"> : Base {',
                "  int value = !add(x, 3);",
                '  string prefix = !strconcat(tag, "_s");',
                "  list<int> ints = [1,2,3];",
                "  bits<4> mask = {1,0,1,0};",
                "  bits<2> small;",
                "  bits<4> mixed;",
                "  let mixed{0} = 1;",
                "  let mixed{1} = 0;",
                "  let mixed{2-3} = small;",
                "  dag pattern = (xA 1:$lhs, 7:$rhs);",
                "}",
                "",
                "class U<list<int> L, bit C> {",
                "  int first = !head(L);",
                "  int sel = !if(C, 1, 2);",
                "}",
                "",
                'def D0 : Inst<2, "AB">;',
                'def D1 : Inst<5, "CD">;',
                "def UsesRecordList { list<Base> defs = [D0, D1]; }",
                "def UX : U<[9,8], 1>;",
                "",
            ]
        ),
        encoding="utf-8",
    )
    return td_path


def test_binding_recordkeeper_and_record_apis(tmp_path: pathlib.Path) -> None:
    td_path = _write_binding_fixture(tmp_path)
    records = binding.ParseTableGen(str(td_path))

    assert isinstance(records, binding.RecordKeeper)
    assert pathlib.Path(records.getInputFilename()) == td_path
    assert records.getClass("MissingClass") is None
    assert records.getDef("MissingDef") is None

    assert [r.getName() for r in records.getAllDerivedDefinitions("Inst")] == ["D0", "D1"]
    classes = binding.StringVector()
    classes.append("Inst")
    assert [r.getName() for r in records.getAllDerivedDefinitions(classes)] == ["D0", "D1"]
    with pytest.raises(RuntimeError):
        records.getAllDerivedDefinitions(["Inst"])

    inst_class = records.getClass("Inst")
    assert isinstance(inst_class, binding.Record)
    assert inst_class.isClass
    assert not inst_class.isAnonymous()
    assert inst_class.isSubClassOf("Base")
    assert inst_class.isSubClassOf(records.getClass("Base"))
    assert len(inst_class.getSuperClasses()) == 1
    assert inst_class.getSuperClasses()[0][0].getName() == "Base"

    template_args = inst_class.getTemplateArgs()
    assert len(template_args) == 2
    assert all(inst_class.isTemplateArg(arg) for arg in template_args)

    value = inst_class.getValue("value")
    assert isinstance(value, binding.RecordVal)
    assert value.getName() == "value"
    assert value.getTypeName() == "int"
    assert isinstance(value.isUsed(), bool)
    assert inst_class.getValueInit("value").getAsString() == value.getValue().getAsString()

    field_loc = inst_class.getFieldLoc("value")
    assert field_loc.isValid()
    assert field_loc.getPointer() is not None
    assert len(inst_class.getLoc()) >= 1
    assert isinstance(inst_class.getForwardDeclarationLocs(), binding.SMLocVector)

    d0 = records.getDef("D0")
    assert isinstance(d0.getDefInit(), binding.DefInit)
    assert d0.getDefInit().isConcrete()
    assert d0.getDefInit().getDef().getName() == "D0"
    assert d0.getRecords().getDef("D1").getName() == "D1"
    assert d0.getValueAsString("prefix") == "AB_s"


def test_binding_init_and_recty_apis(tmp_path: pathlib.Path) -> None:
    init_td = tmp_path / "init_ops.td"
    init_td.write_text(
        "\n".join(
            [
                "class C<int x, string tag = \"Tag\"> {",
                "  int value = !add(x, 3);",
                '  string prefix = !strconcat(tag, "_s");',
                "  list<int> ints = [1, 2, 3];",
                "  bits<4> mask = {1, 0, 1, 0};",
                "  bits<2> small;",
                "  bits<4> mixed;",
                "  let mixed{0} = 1;",
                "  let mixed{1} = 0;",
                "  let mixed{2-3} = small;",
                "}",
                "",
            ]
        ),
        encoding="utf-8",
    )
    init_records = binding.ParseTableGen(str(init_td))
    c_class = init_records.getClass("C")

    add_expr = c_class.getValue("value").getValue()
    assert isinstance(add_expr, binding.BinOpInit)
    assert add_expr.getOpcode() == binding.BinaryOp.ADD
    assert add_expr.getNumOperands() == 2
    assert add_expr.getLHS().getAsString() == "C:x"
    assert add_expr.getRHS().getAsString() == "3"

    concat_expr = c_class.getValue("prefix").getValue()
    assert isinstance(concat_expr, binding.BinOpInit)
    assert concat_expr.getOpcode() == binding.BinaryOp.STRCONCAT

    bits_value = c_class.getValue("mask").getValue()
    assert isinstance(bits_value, binding.BitsInit)
    assert bits_value.getNumBits() == 4
    assert bits_value.isComplete()
    assert not bits_value.allInComplete()
    assert bits_value.getBit(0).getAsString() == "0"

    mixed_bits = c_class.getValue("mixed").getValue()
    var_bit = mixed_bits.getBit(3)
    assert isinstance(var_bit, binding.VarBitInit)
    assert var_bit.getBitNum() == 0
    assert var_bit.getBitVar().getAsString() == "small"

    int_list = c_class.getValue("ints").getValue()
    assert isinstance(int_list, binding.ListInit)
    assert int_list.size() == 3
    assert not int_list.empty()
    assert int_list.getElementType().getAsString() == "int"
    assert int_list.getAsString() == "[1, 2, 3]"
    assert int_list.getValues()[2].getAsString() == "3"

    assert binding.TypedInit.classof(add_expr)
    int_type = c_class.getValue("value").getType()
    list_type = c_class.getValue("ints").getType()
    assert int_type.getRecTyKind() == binding.RecTyKind.IntRecTyKind
    assert int_type.typeIsA(int_type)
    assert int_type.typeIsConvertibleTo(int_type)
    assert int_type.getRecordKeeper().getClass("C").getName() == "C"
    assert list_type.getElementType().getAsString() == "int"
    assert list_type.typeIsA(list_type)
    assert list_type.typeIsConvertibleTo(list_type)

    dag_td = tmp_path / "dag_ops.td"
    dag_td.write_text(
        "\n".join(
            [
                "class Base;",
                "class Base {}",
                "def xA : Base;",
                "class D { dag pattern = (xA 1:$lhs, 2:$rhs); }",
                "",
            ]
        ),
        encoding="utf-8",
    )
    dag_records = binding.ParseTableGen(str(dag_td))
    dag_value = dag_records.getClass("D").getValue("pattern").getValue()
    assert isinstance(dag_value, binding.DagInit)
    assert dag_value.getNumArgs() == 2
    assert dag_value.getOperator().getAsString() == "xA"
    assert dag_value.getArg(0).getAsString() == "1"

    list_record_td = tmp_path / "list_record.td"
    list_record_td.write_text(
        "\n".join(
            [
                "class Base;",
                "class Base {}",
                "class Inst : Base {}",
                "def D0 : Inst;",
                "def D1 : Inst;",
                "def UsesRecordList { list<Base> defs = [D0, D1]; }",
                "",
            ]
        ),
        encoding="utf-8",
    )
    list_record_records = binding.ParseTableGen(str(list_record_td))
    list_of_records = list_record_records.getDef("UsesRecordList").getValue("defs").getValue()
    assert list_of_records.getElementAsRecord(0).getName() == "D0"

    recty_td = tmp_path / "recty.td"
    recty_td.write_text(
        "\n".join(
            [
                "class Base;",
                "class Base {}",
                "class Inst : Base {}",
                "def D0 : Inst;",
                "",
            ]
        ),
        encoding="utf-8",
    )
    recty_records = binding.ParseTableGen(str(recty_td))
    d0_type = recty_records.getDef("D0").getType()
    base_type = recty_records.getClass("Base").getType()
    assert d0_type.getRecTyKind() == binding.RecTyKind.RecordRecTyKind
    assert d0_type.typeIsA(base_type)
    assert d0_type.typeIsConvertibleTo(base_type)
    assert d0_type.isSubClassOf(recty_records.getClass("Base"))

    unary_td = tmp_path / "unary_ternary.td"
    unary_td.write_text(
        "\n".join(
            [
                "class U<list<int> L, bit C> {",
                "  int first = !head(L);",
                "  int sel = !if(C, 1, 2);",
                "}",
                "",
            ]
        ),
        encoding="utf-8",
    )
    unary_records = binding.ParseTableGen(str(unary_td))
    u_class = unary_records.getClass("U")
    head_expr = u_class.getValue("first").getValue()
    assert isinstance(head_expr, binding.UnOpInit)
    assert head_expr.getOpcode() == binding.UnaryOp.HEAD
    assert head_expr.getOperand().getAsString() == "U:L"
    assert head_expr.getNumOperands() == 1

    if_expr = u_class.getValue("sel").getValue()
    assert isinstance(if_expr, binding.TernOpInit)
    assert if_expr.getLHS().getAsString() == "U:C"
    assert if_expr.getMHS().getAsString() == "1"
    assert if_expr.getRHS().getAsString() == "2"
    with pytest.raises(TypeError):
        if_expr.getOpcode()


def test_binding_settheory_and_expander_apis(tmp_path: pathlib.Path) -> None:
    td_path = _write_binding_fixture(tmp_path)
    records = binding.ParseTableGen(str(td_path))

    def Inst(st_obj: binding.SetTheory, rec: binding.Record) -> list[binding.Record]:
        del st_obj, rec
        return [records.getDef("D1")]

    st = binding.SetTheory()
    st.addExpander(Inst)
    assert [r.getName() for r in st.expand(records.getDef("D0"))] == ["D1"]

    class InstExpander:
        def __init__(self, pick: str) -> None:
            self.pick = pick

        def expand(self, st_obj: binding.SetTheory, rec: binding.Record) -> list[binding.Record]:
            del st_obj, rec
            return [records.getDef(self.pick)]

    InstExpander.__name__ = "Inst"
    st_with_class = binding.SetTheory()
    st_with_class.addExpander(InstExpander, "D0")
    assert [r.getName() for r in st_with_class.expand(records.getDef("D1"))] == ["D0"]

    class MyExpander(binding.Expander):
        def expand(self, st_obj: binding.SetTheory, rec: binding.Record) -> list[binding.Record]:
            del st_obj, rec
            return [records.getDef("D0"), records.getDef("D1")]

    expanded = MyExpander().expand(st, records.getDef("D0"))
    assert [r.getName() for r in expanded] == ["D0", "D1"]

    with pytest.raises(RuntimeError):
        binding.SetTheory().addExpander("Inst")
    with pytest.raises(RuntimeError):
        binding.SetTheory().addExpander(Inst, "unexpected-ctor-arg")


def test_binding_module_misc_apis(tmp_path: pathlib.Path) -> None:
    td_path = _write_binding_fixture(tmp_path)
    records = binding.ParseTableGen(str(td_path))
    assert isinstance(records, binding.RecordKeeper)

    assert binding.ParseTableGen(str(tmp_path / "missing.td")) is None
    assert isinstance(binding.getLLVMSourceLoc(), str)
