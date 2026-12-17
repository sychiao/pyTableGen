#pragma once
#include "Views.h"
#include <pybind11/stl_bind.h>
namespace tg {
using StringVector = std::vector<std::string>;
using RecordVector = std::vector<RecordView>;
using RecordValVector = std::vector<Field>;
using RecordMap = std::map<std::string, RecordView>;
using SuperClassVector = std::vector<std::pair<RecordView, Range>>;
using SMLocVector = std::vector<Location>;
struct InitVector : std::vector<py::object> {};
struct StringInitVector : std::vector<py::object> {};
} // namespace tg
PYBIND11_MAKE_OPAQUE(tg::StringVector)
PYBIND11_MAKE_OPAQUE(tg::RecordVector)
PYBIND11_MAKE_OPAQUE(tg::RecordValVector)
PYBIND11_MAKE_OPAQUE(tg::RecordMap)
PYBIND11_MAKE_OPAQUE(tg::SuperClassVector)
PYBIND11_MAKE_OPAQUE(tg::SMLocVector)
PYBIND11_MAKE_OPAQUE(tg::InitVector)
PYBIND11_MAKE_OPAQUE(tg::StringInitVector)
