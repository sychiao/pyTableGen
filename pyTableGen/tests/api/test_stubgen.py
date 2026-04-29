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
    assert (
        "from tablegen import Bits, Class, Dag, Op, Record, RecordKeeper, VarRef"
        in src
    )
    assert "from typing import Any, Literal, overload" in src
    assert "from __future__ import annotations" in src


def _module_class(tree: ast.Module) -> ast.ClassDef:
    for n in tree.body:
        if isinstance(n, ast.ClassDef) and n.name == "Module":
            return n
    raise AssertionError("Module class not found in stub")


def _module_attrs(tree: ast.Module) -> dict[str, str]:
    mod = _module_class(tree)
    return {
        n.target.id: ast.unparse(n.annotation)
        for n in mod.body
        if isinstance(n, ast.AnnAssign) and isinstance(n.target, ast.Name)
    }


def _module_overload_groups(
    tree: ast.Module, method: str
) -> list[tuple[list[str], str]]:
    """Return list of (literal_keys, return_type_str) for each @overload."""
    mod = _module_class(tree)
    out: list[tuple[list[str], str]] = []
    for n in mod.body:
        if not (
            isinstance(n, ast.FunctionDef)
            and n.name == method
            and any(
                isinstance(d, ast.Name) and d.id == "overload"
                for d in n.decorator_list
            )
        ):
            continue
        # the second positional arg is `key`; its annotation is the Literal
        # (or `str` for the fallback overload)
        if len(n.args.args) < 2:
            continue
        key_ann = n.args.args[1].annotation
        if isinstance(key_ann, ast.Subscript) and (
            (isinstance(key_ann.value, ast.Name) and key_ann.value.id == "Literal")
        ):
            slc = key_ann.slice
            elts = slc.elts if isinstance(slc, ast.Tuple) else [slc]
            keys = [e.value for e in elts if isinstance(e, ast.Constant)]
        else:
            keys = []  # the fallback `key: str` overload
        ret = ast.unparse(n.returns) if n.returns else ""
        out.append((keys, ret))
    return out


def test_module_has_def_attrs(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    attrs = _module_attrs(tree)
    assert attrs["Foo"] == "Base"
    assert attrs["Bar"] == "Derived"
    assert attrs["R0"] == "Reg"


def test_module_has_class_attrs(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    attrs = _module_attrs(tree)
    assert attrs["Base"] == "Class"
    assert attrs["Derived"] == "Class"
    assert attrs["Reg"] == "Class"


def test_module_get_overloads_grouped_by_class(
    keeper: tg.RecordKeeper,
) -> None:
    tree = _ast(tg.stubgen(keeper))
    groups = _module_overload_groups(tree, "get")
    # Map class -> set of names from all literal-keyed overloads.
    by_cls: dict[str, set[str]] = {}
    for keys, ret in groups:
        if not keys:
            continue
        cls = ret.removesuffix(" | None")
        by_cls.setdefault(cls, set()).update(keys)
    assert by_cls.get("Base") == {"Foo"}
    assert by_cls.get("Derived") == {"Bar", "Baz"}
    assert {"Op", "R0", "R1"} <= by_cls.get("Reg", set())


def test_module_get_has_str_fallback(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    groups = _module_overload_groups(tree, "get")
    # Last overload should be the str fallback returning `Record | None`.
    keys, ret = groups[-1]
    assert keys == []
    assert ret == "Record | None"


def test_module_get_class_overloads(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    groups = _module_overload_groups(tree, "get_class")
    literal_keys: list[str] = []
    for keys, _ret in groups:
        literal_keys.extend(keys)
    assert {"Base", "Derived", "Reg"} <= set(literal_keys)


def test_module_inherits_recordkeeper(keeper: tg.RecordKeeper) -> None:
    tree = _ast(tg.stubgen(keeper))
    mod = _module_class(tree)
    bases = [ast.unparse(b) for b in mod.bases]
    assert bases == ["RecordKeeper"]


def test_module_handles_keyword_named_def() -> None:
    rk = tg.RecordKeeper.parse_string(
        """
        class Op { int X = 0; }
        def "and" : Op;
        def "or" : Op;
        def regular : Op;
        """
    )
    tree = _ast(tg.stubgen(rk))
    # `and` / `or` are not valid Python identifiers, so they don't appear
    # as Module attributes — but they must still be reachable via get()'s
    # Literal overload so `rk.get("and")` narrows to `Op`.
    attrs = _module_attrs(tree)
    assert "and" not in attrs
    assert "or" not in attrs
    assert attrs["regular"] == "Op"

    groups = _module_overload_groups(tree, "get")
    op_keys: set[str] = set()
    for keys, ret in groups:
        if ret.removesuffix(" | None") == "Op":
            op_keys.update(keys)
    assert {"and", "or", "regular"} <= op_keys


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
