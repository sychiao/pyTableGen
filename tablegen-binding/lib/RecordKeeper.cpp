#include <pybind11/pybind11.h>
#include <pybind11/stl_bind.h>
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/ToolOutputFile.h"
#include "llvm/TableGen/Error.h"
#include "llvm/TableGen/Main.h"
#include "llvm/TableGen/Record.h"

#include "BindType.h"
#include "BindImpl.h"

#include <iostream>

namespace py = pybind11;
using namespace llvm;

namespace {

std::vector<Record *> getAllDerivedDefinitions(RecordKeeper &Self,
                                               std::vector<std::string> &ClassNames);

std::map<std::string, Record *, std::less<>>
getClasses(llvm::RecordKeeper &Self) {
  std::map<std::string, Record *, std::less<>> Ret;
  for (const auto &KV : Self.getClasses())
    Ret[KV.first] = KV.second.get();
  return Ret;
}

std::map<std::string, Record *, std::less<>> getDefs(llvm::RecordKeeper &Self) {
  std::map<std::string, Record *, std::less<>> Ret;
  for (const auto &KV : Self.getDefs())
    Ret[KV.first] = KV.second.get();
  return Ret;
}

std::vector<Record *> getAllDerivedDefinitions(RecordKeeper &Self, py::args Args) {
  auto ClassNames = Args.cast<std::vector<std::string>>();
  return getAllDerivedDefinitions(Self, ClassNames);
}

std::vector<Record *> getAllDerivedDefinitions(RecordKeeper &Self,
                                               std::string ClassName) {
  return Self.getAllDerivedDefinitions(ClassName);
}

std::vector<Record *>
getAllDerivedDefinitions(RecordKeeper &Self,
                         std::vector<std::string> &ClassNames) {
  auto CastVec = std::vector<StringRef>(ClassNames.begin(), ClassNames.end());
  return Self.getAllDerivedDefinitions(
      ArrayRef<StringRef>(CastVec.data(), CastVec.size()));
}

} // namespace

template<>
void Component<py::class_<llvm::RecordKeeper>>::define(py::class_<llvm::RecordKeeper> &cls) {
    cls.def(py::init<>())
      .def("getInputFilename", [](llvm::RecordKeeper &Self) {
            return Self.getInputFilename();
        }, py::return_value_policy::reference)
      .def("getClasses", &getClasses, py::return_value_policy::reference)
      .def("getClass", [](llvm::RecordKeeper &Self, std::string Name) {
            return Self.getClass(Name);
        }, py::return_value_policy::reference, py::arg("Name"))
      .def("getDefs", &getDefs, py::return_value_policy::reference)
      .def("getDef", [](llvm::RecordKeeper &Self, std::string Name){
            return Self.getDef(Name);
        }, py::return_value_policy::reference, py::arg("Name"))
      .def("getAllDerivedDefinitions",
        py::overload_cast<llvm::RecordKeeper&, std::string> (&getAllDerivedDefinitions),
        py::return_value_policy::reference, py::arg("ClassName"))
      .def("getAllDerivedDefinitions",
        py::overload_cast<llvm::RecordKeeper&, std::vector<std::string>&> (&getAllDerivedDefinitions),
        py::return_value_policy::reference, py::arg("ClassNames"))
      .def("getAllDerivedDefinitions",
        py::overload_cast<llvm::RecordKeeper&, py::args> (&getAllDerivedDefinitions), 
        py::return_value_policy::reference)
    ;
}
