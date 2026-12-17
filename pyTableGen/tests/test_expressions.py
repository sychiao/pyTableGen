import pytest
import tablegen.binding as tg


def test_unresolved_expressions(tmp_path):
    p = tmp_path / "expressions.td"
    p.write_text("""class Item<int x> { int n = x; }
class Expr<bit c, int i, Item obj> {
  int choice = !cond(c: i, true: 0);
  int member = obj.n;
  Item pending = Item<i>;
  int sum = !add(i, 2);
}
""")
    expr = tg.parse(str(p)).getClass("Expr")
    cond = expr.getValueInit("choice")
    assert isinstance(cond, tg.CondOpInit)
    assert cond.getNumConds() == 2
    assert cond.getValType().getAsString() == "int"
    assert cond.getCondAndVals()[1][1].getValue() == 0
    assert cond.getVals()[0].getAsString() == "Expr:i"
    with pytest.raises(IndexError):
        cond.getCond(2)
    field = expr.getValueInit("member")
    assert isinstance(field, tg.FieldInit)
    assert field.getFieldName().getValue() == "n"
    assert field.getRecord().getFieldType("n").getAsString() == "int"
    pending = expr.getValueInit("pending")
    assert isinstance(pending, tg.VarDefInit)
    arg = pending.getArg(0)
    assert isinstance(arg, tg.ArgumentInit)
    assert arg.isPositional() and arg.getIndex() == 0
    assert arg.getValue().getAsString() == "Expr:i"
    with pytest.raises(ValueError):
        arg.getName()
    op = expr.getValueInit("sum")
    assert op.getOperand(1).getValue() == 2
    with pytest.raises(IndexError):
        op.getOperand(2)


def test_dag_names_and_types(tmp_path):
    p = tmp_path / "dag.td"
    p.write_text("""def Op;
def X {
  dag args = (Op 5:$rd, 6);
  bits<2> encoding = 1;
  list<int> nums = [3];
}
""")
    x = tg.parse(str(p)).getDef("X")
    dag = x.getValueAsDag("args")
    assert dag.getArgNo("rd") == 0 and dag.getArgNo("missing") is None
    assert dag.getArgNameStr(0) == "rd"
    assert dag.getArgAndNames()[1][1] is None
    assert dag.getOperatorAsDef().getName() == "Op"
    assert dag.getRecordKeeper().getDef("X").getID() == x.getID()
    assert [b.getValue() for b in x.getValueAsBitsInit("encoding").getBits()] == [True, False]
    item = x.getValueAsListInit("nums").getElements()[0]
    assert item.getType().getListTy().getAsString() == "list<int>"
