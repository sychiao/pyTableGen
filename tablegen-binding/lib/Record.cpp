#include "BindImpl.h"
#include "llvm/Support/SMLoc.h"
#include <pybind11/detail/common.h>
#include <pybind11/cast.h>
#include <pybind11/pybind11.h>
#include <vector>
#include <string>
#include <utility>

#include "llvm/TableGen/Record.h"


namespace py = pybind11;
using namespace llvm;

namespace {

std::vector<RecordVal> getValues(Record &Self) { return Self.getValues().vec(); }

std::vector<Init *> getTemplateArgs(Record &Self) {
  return Self.getTemplateArgs().vec();
}

std::vector<SMLoc> getLoc(Record &Self) { return Self.getLoc().vec(); }

std::vector<SMLoc> getForwardDeclarationLocs(Record &Self) {
  return Self.getForwardDeclarationLocs().vec();
}

RecordVal *getValue(Record &Self, std::string Name) { return Self.getValue(Name); }

Init *getValueInit(Record &Self, std::string FieldName) {
  return Self.getValueInit(FieldName);
}

bool isSubClassOf(Record &Self, Record &R) { return Self.isSubClassOf(&R); }

bool isSubClassOf(Record &Self, std::string Name) { return Self.isSubClassOf(Name); }

std::vector<std::pair<Record *, SMRange>> getSuperClasses(Record &Self) {
  return Self.getSuperClasses().vec();
}

} // namespace

template <>
void Component<py::class_<llvm::SMLoc>>::define(py::class_<llvm::SMLoc> &Cls) {
  Cls.def("isValid", &SMLoc::isValid).def("getPointer", &SMLoc::getPointer);
}

template <>
void Component<py::class_<llvm::SMRange>>::define(
    py::class_<llvm::SMRange> &Cls) {}

template <>
void Component<py::class_<llvm::RecordVal>>::define(
    py::class_<llvm::RecordVal> &RecordValClass) {
  RecordValClass.def("getName",
                     [](RecordVal &Self) { return Self.getName().str(); })
      .def("getTypeName",
           [](RecordVal &Self) { return Self.getType()->getAsString(); })
      .def(
          "getType", [](RecordVal &Self) { return Self.getType(); },
          py::return_value_policy::reference)
      .def(
          "getNameInit", [](RecordVal &Self) { return Self.getNameInit(); },
          py::return_value_policy::reference)
      .def(
          "getValue", [](RecordVal &Self) { return Self.getValue(); },
          py::return_value_policy::reference)
      .def("isTemplateArg", &RecordVal::isTemplateArg)
      .def("isUsed", &RecordVal::isUsed);
}

template <>
void Component<py::class_<llvm::Record>>::define(
    py::class_<llvm::Record> &Cls) {
  Cls.def("getID", [](Record &Self) { return Self.getID(); })
      .def(
          "getNameInit", [](Record &Self) { return Self.getNameInit(); },
          py::return_value_policy::reference)
      .def(
          "getDefInit", [](Record &Self) { return Self.getDefInit(); },
          py::return_value_policy::reference)
      .def("getName", [](Record &Self) { return Self.getName().str(); })
      .def("getValues", &getValues)
      .def("getLoc", &getLoc)
      .def("getForwardDeclarationLocs", &getForwardDeclarationLocs)
      .def("getTemplateArgs", &getTemplateArgs)
      .def("isTemplateArg", &Record::isTemplateArg, py::arg("Name"))
      .def("getSuperClasses", &getSuperClasses)
      .def("getType", &llvm::Record::getType,
           py::return_value_policy::reference)
      .def("getRecords", &llvm::Record::getRecords)
      .def("isAnonymous", &llvm::Record::isAnonymous)
      .def("getValueInit", &getValueInit,
           py::return_value_policy::reference, py::arg("FieldName"))
      .def("getValue",
           py::overload_cast<Record &, std::string>(&getValue),
           py::return_value_policy::reference, py::arg("Name"))
      .def("isValueUnset",
           [](Record &Self, std::string FieldName) {
             return Self.isValueUnset(FieldName);
           }, py::arg("FieldName"))
      .def("isSubClassOf",
           py::overload_cast<Record &, Record &>(&isSubClassOf), py::arg("R"))
      .def("isSubClassOf", py::overload_cast<Record &, std::string>(
                               &isSubClassOf), py::arg("Name"))
      .def("getFieldLoc",
           [](Record &Self, std::string FieldName) {
             return Self.getFieldLoc(FieldName);
           }, py::arg("FieldName"))
      .def("getValueAsString",
           [](Record &Self, std::string FieldName) {
             return Self.getValueAsString(FieldName).str();
           }, py::arg("FieldName"))
      .def("getValueAsBitsInit",
           [](Record &Self, std::string FieldName) {
             return Self.getValueAsBitsInit(FieldName);
           }, py::arg("FieldName"))
      .def("getValueAsListInit",
           [](Record &Self, std::string FieldName) {
             return Self.getValueAsListInit(FieldName);
           }, py::arg("FieldName"))
      .def_property_readonly("isClass", &Record::isClass);
}
