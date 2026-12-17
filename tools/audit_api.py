"""Inventory public TableGen methods without generating any binding code."""
import argparse
import ast
from pathlib import Path
import subprocess

from clang import cindex as ci


def inspect(build, compiler):
    resource = subprocess.check_output([compiler, "-print-resource-dir"], text=True).strip()
    args = ["-std=c++17", "-resource-dir=" + resource]
    args.extend("-I" + str(p) for p in build)
    unit = ci.Index.create().parse(
        "api.cpp", args=args,
        unsaved_files=[("api.cpp", '#include "llvm/TableGen/Record.h"\n#include "llvm/TableGen/SetTheory.h"\n')],
        options=ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES,
    )
    for d in unit.diagnostics:
        if d.severity >= ci.Diagnostic.Error:
            raise RuntimeError(str(d))
    result = {}
    for ns in unit.cursor.get_children():
        if ns.spelling != "llvm":
            continue
        for cls in ns.get_children():
            name = cls.spelling
            if not (name.endswith(("Init", "RecTy")) or name in {"Record", "RecordVal", "RecordKeeper", "SetTheory"}):
                continue
            if not cls.is_definition() or cls.kind != ci.CursorKind.CLASS_DECL:
                continue
            for method in cls.get_children():
                if method.kind != ci.CursorKind.CXX_METHOD or method.access_specifier != ci.AccessSpecifier.PUBLIC:
                    continue
                if method.spelling.startswith("operator"):
                    continue
                result.setdefault((name, method.spelling), set()).add(method.type.spelling)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--llvm17", nargs="+", required=True)
    parser.add_argument("--llvm21", nargs="+", required=True)
    parser.add_argument("--compiler", default="clang++")
    parser.add_argument("--libclang")
    args = parser.parse_args()
    if args.libclang:
        ci.Config.set_library_file(args.libclang)
    old, new = (inspect(paths, args.compiler) for paths in (args.llvm17, args.llvm21))
    root = Path(__file__).resolve().parents[1]
    tests = set()
    for test in (root / "pyTableGen/tests").glob("test*.py"):
        tests.update(n.attr for n in ast.walk(ast.parse(test.read_text())) if isinstance(n, ast.Attribute))
    import tablegen.binding as tg
    print("# LLVM TableGen API inventory\n")
    print("Public method names declared in Record.h and SetTheory.h, grouped across overloads. "
          "See [audit scope and reproduction](../tools/audit.md).\n")
    print("| Class | Method | LLVM | Python | Test name reference |")
    print("|---|---|---|---|---|")
    for cls, name in sorted(old.keys() | new.keys()):
        key = cls, name
        versions = ("21" if key not in old else "17" if key not in new else
                    "both (changed)" if old[key] != new[key] else "both")
        if hasattr(getattr(tg, cls, None), name):
            status = "present"
        elif name.startswith(("set", "add", "remove", "append", "resolve", "dump", "print", "save", "check", "mark", "emit", "getNew", "start", "stop", "update", "clone", "convert", "Profile", "Fold")) or name in {"get", "classof", "begin", "end", "getTimer", "getImpl", "getCastTo", "getListConcat", "getStrConcat", "CompareInit"} or name.endswith(("_begin", "_end")):
            status = "excluded"
        else:
            status = "gap"
        print(f"| {cls} | {name} | {versions} | {status} | {'yes' if name in tests else '—'} |")


if __name__ == "__main__":
    main()
