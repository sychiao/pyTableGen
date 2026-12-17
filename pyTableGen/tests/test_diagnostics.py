import pytest
import tablegen.binding as tg


def test_recover_after_error(tmp_path):
    p = tmp_path / "bad.td"
    with pytest.raises(FileNotFoundError):
        tg.parse(str(p))
    p.write_text("class A;\ndef X : Missing;\n")
    with pytest.raises(SyntaxError) as caught:
        tg.parse(str(p), macros=["FLAG"])
    error = caught.value
    assert error.filename == str(p)
    assert error.lineno == 2 and error.offset > 0
    assert "Missing" in error.text
    assert tg.ParseTableGen(str(p)) is None
    p.write_text("def Good;")
    assert tg.parse(str(p)).getDef("Good").getName() == "Good"


def test_diagnostic_from_include(tmp_path):
    bad = tmp_path / "bad.td"
    bad.write_text("def Y : Unknown;")
    root = tmp_path / "main.td"
    root.write_text('include "bad.td"')
    with pytest.raises(SyntaxError) as caught:
        tg.parse(str(root), [str(tmp_path)], ["A", "B"])
    assert caught.value.filename.endswith("bad.td")
    assert caught.value.lineno == 1
