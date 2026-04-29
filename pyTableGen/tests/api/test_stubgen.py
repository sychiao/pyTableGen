"""M8: stubgen — emit a `.pyi` from a parsed RecordKeeper."""

from __future__ import annotations

import ast
import pathlib
import subprocess
import sys
import textwrap

import tablegen as tg


def _ast(src: str) -> ast.Module:
    return ast.parse(src)


def _classnames(tree: ast.Module) -> list[str]:
    return [n.name for n in tree.body if isinstance(n, ast.ClassDef)]


def _annotations(tree: ast.Module) -> dict[str, str]:
    out: dict[str, str] = {}
    for n in tree.body:
        if isinstance(n, ast.AnnAssign) and isinstance(n.target, ast.Name):
            out[n.target.id] = ast.unparse(n.annotation)
    return out


def _class_field_annotations(tree: ast.Module, class_name: str) -> dict[str, str]:
    for n in tree.body:
        if isinstance(n, ast.ClassDef) and n.name == class_name:
            return {
                inner.target.id: ast.unparse(inner.annotation)
                for inner in n.body
                if isinstance(inner, ast.AnnAssign)
                and isinstance(inner.target, ast.Name)
            }
    raise AssertionError(f"class {class_name} not in stub")


def _class_bases(tree: ast.Module, class_name: str) -> list[str]:
    for n in tree.body:
        if isinstance(n, ast.ClassDef) and n.name == class_name:
            return [ast.unparse(b) for b in n.bases]
    raise AssertionError(f"class {class_name} not in stub")


def test_stub_is_parseable_python(keeper: tg.RecordKeeper) -> None:
    src = tg.stubgen(keeper)
    _ast(src)  # raises SyntaxError if malformed


def test_stub_declares_each_class(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    names = _classnames(tree)
    for c in keeper.classes():
        assert c.NAME in names


def test_stub_class_inherits_from_td_base(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    assert _class_bases(tree, "Derived") == ["Base"]


def test_stub_field_types(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    base_fields = _class_field_annotations(tree, "Base")
    assert base_fields["Width"] == "int"
    assert base_fields["Name"] == "str"
    assert base_fields["Tags"] == "list[int]"

    derived_fields = _class_field_annotations(tree, "Derived")
    assert derived_fields["Encoding"] == "Bits"


def test_stub_record_recty_uses_class_name(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    reg_fields = _class_field_annotations(tree, "Reg")
    assert reg_fields["Aliases"] == "list[Reg]"


def test_stub_def_annotations(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    annotations = _annotations(tree)
    assert annotations["Foo"] == "Base"
    assert annotations["Bar"] == "Derived"
    assert annotations["Baz"] == "Derived"


def test_stub_topo_order_classes(keeper: tg.RecordKeeper) -> None:
    src = tg.stubgen(keeper)
    tree = _ast(src)
    names = _classnames(tree)
    # Base must precede any class that inherits from it.
    assert names.index("Base") < names.index("Derived")


def test_stub_skips_non_identifier_names() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        class Ok { int X = 0; }
        def Good : Ok;
        """
    )
    src = tg.stubgen(rk)
    _ast(src)
    assert "class Ok" in src
    assert "Good: Ok" in src


def test_stub_imports_friendly_api(keeper: tg.RecordKeeper) -> None:
    src = tg.stubgen(keeper)
    assert "from tablegen import Bits, Class, Dag, Op, Record, VarRef" in src
    assert "from __future__ import annotations" in src


def test_cli_stubgen(tmp_path: pathlib.Path) -> None:
    td = tmp_path / "x.td"
    td.write_text(
        textwrap.dedent(
            """
            class C { int N = 0; }
            def D : C;
            """
        ),
        encoding="utf-8",
    )
    out = tmp_path / "x.pyi"
    # Inherit the running interpreter's path so the subprocess can find
    # the in-tree `tablegen` package via the same conftest sys.path tweak.
    import os

    env = dict(os.environ)
    env["PYTHONPATH"] = os.pathsep.join(
        [str(pathlib.Path(tg.__file__).resolve().parent.parent)]
        + ([env["PYTHONPATH"]] if env.get("PYTHONPATH") else [])
    )
    proc = subprocess.run(
        [
            sys.executable,
            "-m",
            "tablegen",
            "stubgen",
            str(td),
            "-o",
            str(out),
        ],
        capture_output=True,
        text=True,
        env=env,
    )
    assert proc.returncode == 0, proc.stderr
    src = out.read_text(encoding="utf-8")
    _ast(src)
    assert "class C" in src
    assert "D: C" in src
