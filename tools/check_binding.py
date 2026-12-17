"""Run pytest against this build and check leaks before CPython finalization."""
import ctypes
import gc
from pathlib import Path
import sys

import pytest
import tablegen.binding as binding


def main() -> int:
    expected = Path(sys.argv[1])
    if not expected.samefile(binding.__file__):
        raise RuntimeError(f"Loaded {binding.__file__}, expected {expected}")
    result = pytest.main(["-q", sys.argv[2]])
    if "--lsan" in sys.argv:
        # Check while CPython and pytest globals are still reachable. Running
        # after interpreter teardown reports orphaned interpreter allocations.
        gc.collect()
        check = ctypes.CDLL(None).__lsan_do_leak_check
        check.restype = None
        check()
    return int(result)


if __name__ == "__main__":
    sys.exit(main())
