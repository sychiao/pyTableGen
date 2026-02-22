#include "BindImpl.h"
#include "BindSetTheory.h"
#include "BindType.h"
#include "TGParser.h"
// #include "llvm/IR/Instructions.h"
#include "llvm/Support/ErrorOr.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/TableGen/Record.h"
#include "llvm/Support/SMLoc.h"
#include <llvm/TableGen/Parser.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl_bind.h>
#include <string>

using namespace llvm;

extern std::string getLLVMSourceRoot();

namespace {

RecordKeeper *parseTableGen(std::string InputFileName,
                            std::vector<std::string> IncludeDirs,
                            std::vector<std::string> Macros) {
  RecordKeeper *Records = new RecordKeeper();
  auto SrcMgr = SourceMgr();
  ErrorOr<std::unique_ptr<MemoryBuffer>> FileOrErr =
      MemoryBuffer::getFile(InputFileName);

  if (FileOrErr.getError()) {
    return nullptr;
  }

  SrcMgr.AddNewSourceBuffer(std::move(*FileOrErr), SMLoc());
  SrcMgr.setIncludeDirs(IncludeDirs);
  if (TableGenParseFile(SrcMgr, *Records, Macros))
    return nullptr;

  return Records;
}

RecordKeeper *parseTableGen(std::string InputFileName) {
  return parseTableGen(InputFileName, std::vector<std::string>(),
                       std::vector<std::string>());
}

RecordKeeper *parseTableGen(std::string InputFileName,
                            std::vector<std::string> IncludeDirs) {
  return parseTableGen(InputFileName, IncludeDirs, std::vector<std::string>());
}

PYBIND11_MODULE(binding, M) {
  M.attr("__name__") = "tablegen.binding";
  M.doc() = "pybind11 example plugin";

  /* for pybind11-stubgen we need define class first then define method*/
  BindingRegistry Registry(M);

  Registry.declare_component<py::class_<llvm::RecordKeeper>>("RecordKeeper");
  Registry.declare_component<py::class_<llvm::Record>>("Record");
  Registry.declare_component<py::class_<llvm::RecordVal>>("RecordVal");
  Registry.declare_component<py::class_<llvm::SMLoc>>("SMLoc");
  Registry.declare_component<py::class_<llvm::SMRange>>("SMRange");

  Registry.declare_component<py::enum_<llvm::RecTy::RecTyKind>>("RecTyKind");
  Registry.declare_component<py::class_<llvm::RecTy>>("RecTy");
  Registry.declare_component<py::class_<llvm::BitRecTy, llvm::RecTy>>("BitRecTy");
  Registry.declare_component<py::class_<llvm::BitsRecTy, llvm::RecTy>>("BitsRecTy");
  Registry.declare_component<py::class_<llvm::DagRecTy, llvm::RecTy>>("DagRecTy");
  Registry.declare_component<py::class_<llvm::IntRecTy, llvm::RecTy>>("IntRecTy");
  Registry.declare_component<py::class_<llvm::ListRecTy, llvm::RecTy>>("ListRecTy");
  Registry.declare_component<py::class_<llvm::RecordRecTy, llvm::RecTy>>("RecordRecTy");
  Registry.declare_component<py::class_<llvm::StringRecTy, llvm::RecTy>>("StringRecTy");

  Registry.declare_component<py::enum_<BindInit::InitKind>>("InitKind");
  Registry.declare_component<py::enum_<BindBinOpInit::BinaryOp>>("BinaryOp");
  Registry.declare_component<py::enum_<BindUnOpInit::UnaryOp>>("UnaryOp");
  Registry.declare_component<py::enum_<llvm::StringInit::StringFormat>>("StringFormat");
  Registry.declare_component<py::class_<llvm::Init>>("Init");
  Registry.declare_component<py::class_<llvm::TypedInit, llvm::Init>>("TypedInit");
  Registry.declare_component<py::class_<llvm::UnsetInit, llvm::Init>>("UnsetInit");
  Registry.declare_component<py::class_<llvm::BitInit, llvm::TypedInit>>("BitInit");
  Registry.declare_component<py::class_<llvm::BitsInit, llvm::TypedInit>>("BitsInit");
  Registry.declare_component<py::class_<llvm::IntInit, llvm::TypedInit>>("IntInit");
  Registry.declare_component<py::class_<llvm::StringInit, llvm::TypedInit>>("StringInit");
  Registry.declare_component<py::class_<llvm::ListInit, llvm::TypedInit>>("ListInit");
  Registry.declare_component<py::class_<llvm::DagInit, llvm::TypedInit>>("DagInit");
  Registry.declare_component<py::class_<llvm::OpInit, llvm::TypedInit>>("OpInit");
  Registry.declare_component<py::class_<llvm::BinOpInit, llvm::OpInit>>("BinOpInit");
  Registry.declare_component<py::class_<llvm::UnOpInit, llvm::OpInit>>("UnOpInit");
  Registry.declare_component<py::class_<llvm::TernOpInit, llvm::OpInit>>("TernOpInit");
  Registry.declare_component<py::class_<llvm::DefInit, llvm::TypedInit>>("DefInit");
  Registry.declare_component<py::class_<llvm::VarInit, llvm::TypedInit>>("VarInit");
  Registry.declare_component<py::class_<llvm::VarBitInit, llvm::TypedInit>>("VarBitInit");

  Registry.declare_component<PySetTheoryClass>("SetTheory");
  Registry.declare_component<PyExpanderClass>("Expander");

  /*define method*/
  py::bind_vector<std::vector<std::string>>(M, "StringVector");
  py::implicitly_convertible<py::iterable, std::vector<std::string>>();
  py::bind_vector<RecordVector>(M, "RecordVector");
  py::bind_vector<RecordValVector>(M, "RecordValVector");
  py::bind_vector<SMLocVector>(M, "SMLocVector");
  py::bind_map<RecordMap>(M, "RecordMap");
  py::bind_vector<InitVector>(M, "InitVector");
  py::bind_vector<StringInitVector>(M, "StringInitVector");
  py::bind_vector<SuperClassVector>(M, "SuperClassVector");
  Registry.define_methods();

  M.def("getLLVMSourceLoc", &getLLVMSourceRoot);
  M.def("ParseTableGen", py::overload_cast<std::string>(&parseTableGen));
  M.def(
      "ParseTableGen",
      py::overload_cast<std::string, std::vector<std::string>>(&parseTableGen));
  M.def("ParseTableGen",
        py::overload_cast<std::string, std::vector<std::string>,
                          std::vector<std::string>>(&parseTableGen));
}

} // namespace
