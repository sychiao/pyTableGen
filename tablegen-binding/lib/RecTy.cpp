#include <pybind11/detail/common.h>
#include <pybind11/pybind11.h>

#include "llvm/TableGen/Record.h"
#include "BindImpl.h"
#include <vector>

namespace py = pybind11;
using namespace llvm;

namespace {

std::vector<Record *> getClasses(RecordRecTy &Self) {
  return Self.getClasses().vec();
}

} // namespace

template<>
void Component<py::enum_<llvm::RecTy::RecTyKind>>::define(py::enum_<llvm::RecTy::RecTyKind> &Cls) {
  Cls.value("BitRecTyKind",    RecTy::RecTyKind::BitRecTyKind)
     .value("BitsRecTyKind",   RecTy::RecTyKind::BitsRecTyKind)
     .value("IntRecTyKind",    RecTy::RecTyKind::IntRecTyKind)
     .value("StringRecTyKind", RecTy::RecTyKind::StringRecTyKind)
     .value("ListRecTyKind",   RecTy::RecTyKind::ListRecTyKind)
     .value("DagRecTyKind",    RecTy::RecTyKind::DagRecTyKind)
     .value("RecordRecTyKind", RecTy::RecTyKind::RecordRecTyKind)
  ;
}

template<>
void Component<py::class_<llvm::RecTy>>::define(py::class_<llvm::RecTy> &Cls) {
  Cls.def("getRecTyKind", &llvm::RecTy::getRecTyKind)
    .def("getRecordKeeper", &llvm::RecTy::getRecordKeeper)
    .def("getAsString",  &llvm::RecTy::getAsString)
    .def("typeIsConvertibleTo", &llvm::RecTy::typeIsConvertibleTo)
    .def("typeIsA", &llvm::RecTy::typeIsA);
}

template<>
void Component<py::class_<llvm::BitRecTy, llvm::RecTy>>::define(py::class_<llvm::BitRecTy, llvm::RecTy> &Cls) {
  Cls.def("getAsString", &llvm::BitRecTy::getAsString)
     .def("typeIsConvertibleTo", &llvm::BitRecTy::typeIsConvertibleTo)
    ;
}

template<>
void Component<py::class_<llvm::BitsRecTy, llvm::RecTy>>::define(py::class_<llvm::BitsRecTy, llvm::RecTy> &Cls) {
  Cls.def("getAsString", &llvm::BitsRecTy::getAsString)
     .def("getNumBits", &llvm::BitsRecTy::getNumBits)
     .def("typeIsConvertibleTo", &llvm::BitsRecTy::typeIsConvertibleTo)
    ;
}

template<>
void Component<py::class_<llvm::DagRecTy, llvm::RecTy>>::define(py::class_<llvm::DagRecTy, llvm::RecTy> &Cls) {
  Cls.def("getAsString", &llvm::DagRecTy::getAsString);
}

template<>
void Component<py::class_<llvm::IntRecTy, llvm::RecTy>>::define(py::class_<llvm::IntRecTy, llvm::RecTy> &Cls) {
  Cls.def("getAsString", &llvm::IntRecTy::getAsString)
     .def("typeIsConvertibleTo", &llvm::IntRecTy::typeIsConvertibleTo)
    ;
}

template<>
void Component<py::class_<llvm::ListRecTy, llvm::RecTy>>::define(py::class_<llvm::ListRecTy, llvm::RecTy> &Cls) {
  Cls.def("getAsString", &llvm::ListRecTy::getAsString)
     .def("getElementType", &llvm::ListRecTy::getElementType, py::return_value_policy::reference)
     .def("typeIsA",  &llvm::ListRecTy::typeIsA)
     .def("typeIsConvertibleTo", &llvm::ListRecTy::typeIsConvertibleTo)
    ;
}

template<>
void Component<py::class_<llvm::RecordRecTy, llvm::RecTy>>::define(py::class_<llvm::RecordRecTy, llvm::RecTy> &Cls) {
  Cls.def("getClasses", &getClasses)
     .def("getAsString", &llvm::RecordRecTy::getAsString)
     .def("isSubClassOf", &llvm::RecordRecTy::isSubClassOf)
     .def("typeIsA", &llvm::RecordRecTy::typeIsA)
     .def("typeIsConvertibleTo", &llvm::RecordRecTy::typeIsConvertibleTo)
    ;
}

template<>
void Component<py::class_<llvm::StringRecTy, llvm::RecTy>>::define(py::class_<llvm::StringRecTy, llvm::RecTy> &Cls) {
  Cls.def("getAsString", &llvm::StringRecTy::getAsString)
     .def("typeIsConvertibleTo", &llvm::StringRecTy::typeIsConvertibleTo)
    ;
}

