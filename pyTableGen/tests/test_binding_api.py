from __future__ import annotations

import pathlib

import tablegen.binding as binding


def _write_basic_tablegen_example(path: pathlib.Path) -> pathlib.Path:
    td_path = path / "basic.td"
    td_path.write_text(
        "\n".join(
            [
                'class Base { string S = "hello"; }',
                "def MyDef : Base;",
                "",
            ]
        ),
        encoding="utf-8",
    )
    return td_path


def test_parse_tablegen_parses_tempfile_and_exposes_record_api(tmp_path: pathlib.Path) -> None:
    td_path = _write_basic_tablegen_example(tmp_path)

    records = binding.ParseTableGen(str(td_path))

    assert isinstance(records, binding.RecordKeeper)
    assert pathlib.Path(records.getInputFilename()) == td_path
    assert "MyDef" in records.getDefs()

    record = records.getDef("MyDef")
    assert isinstance(record, binding.Record)
    assert record.getName() == "MyDef"
    assert record.isSubClassOf("Base")
    assert record.getValueAsString("S") == "hello"


def test_parse_tablegen_supports_all_python_overloads(tmp_path: pathlib.Path) -> None:
    td_path = _write_basic_tablegen_example(tmp_path)

    one_arg = binding.ParseTableGen(str(td_path))
    two_args = binding.ParseTableGen(str(td_path), [])
    three_args = binding.ParseTableGen(str(td_path), [], [])

    assert "MyDef" in one_arg.getDefs()
    assert "MyDef" in two_args.getDefs()
    assert "MyDef" in three_args.getDefs()


def test_parse_tablegen_uses_include_dirs_argument(tmp_path: pathlib.Path) -> None:
    include_dir = tmp_path / "include"
    include_dir.mkdir()
    (include_dir / "common.td").write_text(
        'class Base { string S = "from-include"; }\n',
        encoding="utf-8",
    )

    main = tmp_path / "main.td"
    main.write_text(
        "\n".join(
            [
                'include "common.td"',
                "def MyDef : Base;",
                "",
            ]
        ),
        encoding="utf-8",
    )

    records = binding.ParseTableGen(str(main), [str(include_dir)])

    assert records.getDef("MyDef").getValueAsString("S") == "from-include"
