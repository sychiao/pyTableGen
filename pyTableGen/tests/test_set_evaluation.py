import pytest
import tablegen.binding as tg


@pytest.fixture
def sets(tmp_path):
    path = tmp_path / "sets.td"
    path.write_text("""class Element;
def R0 : Element;
def R1 : Element;
def R2 : Element;
def add;
def sub;
def sequence;
def shl;
def custom;
class Group { list<Element> members = [R1, R0, R1]; }
def G : Group;
def Expr {
  dag union = (add R0, G, R2);
  dag difference = (sub (add R0, R1), R0);
  dag seq = (sequence "R%u", 2, 0);
  dag missing = (sequence "R%u", 0, 3);
  dag invalid = (sequence "R%u", 0, 2, 0);
  dag shift = (shl (add R0, R1), -1);
  dag other = (custom R1, R2);
  dag incomplete = (sub R0);
}
""")
    return tg.parse(str(path))


def names(records):
    return [r.getName() for r in records]


def test_evaluate(sets):
    st = tg.SetTheory()
    st.addFieldExpander("Group", "".join(["mem", "bers"]))
    expr = sets.getDef("Expr").getValueInit
    assert names(st.expand(sets.getDef("G"))) == ["R1", "R0"]
    assert names(st.evaluate(expr("union"))) == ["R0", "R1", "R2"]
    assert names(st.evaluate(expr("difference"))) == ["R1"]
    assert names(st.evaluate(expr("seq"))) == ["R2", "R1", "R0"]
    assert names(st.evaluate([sets.getGlobal("R1"), expr("union")])) == ["R1", "R0", "R2"]
    assert names(st.evaluate([])) == []


def test_validate_before_llvm(sets):
    st = tg.SetTheory()
    expr = sets.getDef("Expr").getValueInit
    for field in ("invalid", "shift", "incomplete", "other"):
        with pytest.raises(ValueError):
            st.evaluate(expr(field))
    with pytest.raises(KeyError):
        st.evaluate(expr("missing"))
    with pytest.raises(TypeError):
        st.evaluate(tg.IntInit.get(sets, 0))
    st.addFieldExpander("Group", "unknown")
    with pytest.raises(KeyError):
        st.expand(sets.getDef("G"))
    st.addFieldExpander("Group", "members")
    assert names(st.expand(sets.getDef("G"))) == ["R1", "R0"]


def test_custom_operator(sets):
    st = tg.SetTheory()
    dag = sets.getDef("Expr").getValueAsDag("other")

    def reverse(theory, expr):
        return theory.evaluate(expr.getArgs()[::-1])

    st.addOperator("custom", reverse)
    assert names(st.evaluate(dag)) == ["R2", "R1"]
    other = tg.parse(sets.getInputFilename())
    st.addOperator("custom", lambda *_: [other.getDef("R1")])
    with pytest.raises(ValueError):
        st.evaluate(dag)


def test_callback_failure_does_not_cache_empty_result(sets):
    st = tg.SetTheory()
    attempts = []

    def Group(theory, record):
        attempts.append(record)
        if len(attempts) == 1:
            raise LookupError("try again")
        return theory.evaluate(record.getValueInit("members"))

    st.addExpander(Group)
    with pytest.raises(LookupError, match="try again"):
        st.expand(sets.getDef("G"))
    assert names(st.expand(sets.getDef("G"))) == ["R1", "R0"]
    assert len(attempts) == 2
