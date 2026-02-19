from __future__ import annotations

import ast
import pathlib

import tablegen.binding as binding


STUB_PATH = pathlib.Path(__file__).resolve().parents[1] / "src" / "tablegen" / "binding.pyi"


def _stub_module_ast() -> ast.Module:
    return ast.parse(STUB_PATH.read_text(encoding="utf-8"))


def _stub_all_names(module_ast: ast.Module) -> list[str]:
    for node in module_ast.body:
        if isinstance(node, ast.Assign):
            for target in node.targets:
                if isinstance(target, ast.Name) and target.id == "__all__":
                    assert isinstance(node.value, ast.List)
                    names: list[str] = []
                    for element in node.value.elts:
                        assert isinstance(element, ast.Constant)
                        assert isinstance(element.value, str)
                        names.append(element.value)
                    return names
    raise AssertionError("Could not find __all__ in binding.pyi")


def _parse_tablegen_overloads(module_ast: ast.Module) -> list[ast.FunctionDef]:
    overloads: list[ast.FunctionDef] = []
    for node in module_ast.body:
        if not isinstance(node, ast.FunctionDef):
            continue
        if node.name != "ParseTableGen":
            continue
        if not node.decorator_list:
            continue
        for dec in node.decorator_list:
            if isinstance(dec, ast.Attribute) and dec.attr == "overload":
                overloads.append(node)
                break
    return overloads


def test_stub_file_is_valid_python_typing_syntax() -> None:
    assert STUB_PATH.exists()
    _stub_module_ast()


def test_stub_all_names_exist_in_runtime_module() -> None:
    module_ast = _stub_module_ast()
    exported = _stub_all_names(module_ast)
    missing = [name for name in exported if not hasattr(binding, name)]
    assert not missing, f"Names exported in stub but missing at runtime: {missing}"


def test_stub_lists_expected_parse_tablegen_overloads() -> None:
    module_ast = _stub_module_ast()
    overloads = _parse_tablegen_overloads(module_ast)
    assert len(overloads) == 3
    arg_counts = sorted(len([a for a in ov.args.args if a.arg != "self"]) for ov in overloads)
    assert arg_counts == [1, 2, 3]

    for ov in overloads:
        assert ov.returns is not None
        assert isinstance(ov.returns, ast.Name)
        assert ov.returns.id == "RecordKeeper"
