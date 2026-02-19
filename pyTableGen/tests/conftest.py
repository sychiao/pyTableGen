from __future__ import annotations

import pathlib
import sys


def _ensure_src_on_path() -> None:
    root = pathlib.Path(__file__).resolve().parents[1]
    src_dir = root / "src"
    src_str = str(src_dir)
    if src_str not in sys.path:
        sys.path.insert(0, src_str)


_ensure_src_on_path()
