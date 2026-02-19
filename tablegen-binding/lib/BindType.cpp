#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>
#include <pybind11/stl_bind.h>
#include <vector>
#include <string>
#include "BindType.h"

namespace py = pybind11;
using namespace llvm;


static void defType(py::module& M) {
    py::bind_vector<std::vector<std::string>>(M, "StringVector");
    py::implicitly_convertible<py::iterable, std::vector<std::string>>();
    py::bind_vector<RecordVector>(M, "RecordVector");
    py::bind_vector<RecordValVector>(M, "RecordValVector");
    py::bind_vector<SMLocVector>(M, "SMLocVector");
    py::bind_map<RecordMap>(M, "RecordMap");
    py::bind_vector<InitVector>(M, "InitVector");
    py::bind_vector<StringInitVector>(M, "StringInitVector");
    py::bind_vector<SuperClassVector>(M, "SuperClassVector");
}