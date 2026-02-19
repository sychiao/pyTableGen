#include "BindImpl.h"
#include "BindType.h"
#include "TGParser.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Support/ErrorOr.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/TableGen/Record.h"
#include "llvm/Support/SMLoc.h"
#include <llvm/TableGen/Parser.h>
#include "llvm/TableGen/SetTheory.h"
#include <memory>
#include <pybind11/cast.h>
#include <pybind11/gil.h>
#include <pybind11/detail/common.h>
#include <object.h>
#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>
#include <pybind11/stl_bind.h>
#include <string>
#include <vector>
#include <utility>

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

class PySetTheory {
public:
  PySetTheory() : Owned(std::make_shared<SetTheory>()), ST(Owned.get()) {}

  static PySetTheory borrowed(SetTheory *S) { return PySetTheory(S); }

  py::object expand(Record *Set) const {
    const SetTheory::RecVec *Result = ST->expand(Set);
    if (!Result)
      return py::none();
    return py::cast(*Result);
  }

  void addFieldExpander(const std::string &ClassName,
                        const std::string &FieldName) const {
    ST->addFieldExpander(ClassName, FieldName);
  }

  void addExpander(const std::string &ClassName, py::object ExpanderOrType,
                   py::args CtorArgs, py::kwargs CtorKwargs) const;

  SetTheory &get() const { return *ST; }

  static std::string inferExpanderName(py::object ExpanderOrType,
                                       py::object Instance);

private:
  explicit PySetTheory(SetTheory *S) : ST(S) {}

  std::shared_ptr<SetTheory> Owned;
  SetTheory *ST;
};

class PythonCallbackExpander final : public SetTheory::Expander {
public:
  explicit PythonCallbackExpander(py::object Fn) : Callback(std::move(Fn)) {}

private:
  void anchor() override {}

public:
  void expand(SetTheory &ST, Record *Rec, SetTheory::RecSet &Elts) override {
    py::gil_scoped_acquire const Gil;
    py::object const Result = Callback(
        PySetTheory::borrowed(&ST),
        py::cast(Rec, py::return_value_policy::reference));

    if (Result.is_none())
      return;
    for (py::handle const Item : Result)
      Elts.insert(Item.cast<Record *>());
  }

private:
  py::object Callback;
};

std::string PySetTheory::inferExpanderName(py::object ExpanderOrType,
                                           py::object Instance) {
  py::gil_scoped_acquire const Gil;
  if (PyType_Check(ExpanderOrType.ptr()))
    return py::str(ExpanderOrType.attr("__name__"));
  if (PyCallable_Check(ExpanderOrType.ptr()) &&
      py::hasattr(ExpanderOrType, "__name__"))
    return py::str(ExpanderOrType.attr("__name__"));
  return py::str(Instance.attr("__class__").attr("__name__"));
}

void PySetTheory::addExpander(const std::string &ClassName,
                              py::object ExpanderOrType, py::args CtorArgs,
                              py::kwargs CtorKwargs) const {
  py::gil_scoped_acquire const Gil;
  py::object Instance = ExpanderOrType;
  if (PyType_Check(ExpanderOrType.ptr())) {
    if (CtorKwargs && py::len(CtorKwargs) > 0)
      Instance = ExpanderOrType(*CtorArgs, **CtorKwargs);
    else
      Instance = ExpanderOrType(*CtorArgs);
  } else if (py::len(CtorArgs) > 0 || (CtorKwargs && py::len(CtorKwargs) > 0)) {
    py::pybind11_fail(
        "addExpander(): constructor args are only valid when passing an "
        "Expander class/type");
  }

  py::object Callback;
  if (py::hasattr(Instance, "expand"))
    Callback = Instance.attr("expand");
  else if (PyCallable_Check(Instance.ptr()))
    Callback = Instance;
  else
    py::pybind11_fail(
        "addExpander(): expander must be a callable or define expand(st, rec)");

  ST->addExpander(ClassName,
                  std::unique_ptr<SetTheory::Expander>(
                      new PythonCallbackExpander(std::move(Callback))));
}

class PyExpander : public SetTheory::Expander {
private:
  virtual void anchor() override {};

public:
  ~PyExpander() = default;
  void expand(SetTheory &ST, Record *Rec,
              llvm::SetTheory::RecSet &Elts) override {
    py::gil_scoped_acquire const Gil;
    py::function const Override =
        py::get_override(static_cast<const SetTheory::Expander *>(this),
                         "expand");
    if (!Override)
      py::pybind11_fail("Tried to call pure virtual function \"Expander.expand\"");

    py::object const Result = Override(PySetTheory::borrowed(&ST),
                                 py::cast(Rec, py::return_value_policy::reference));
    if (Result.is_none())
      return;

    for (py::handle const Item : Result)
      Elts.insert(Item.cast<Record *>());
  };
};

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

  auto PySetTheoryCls = py::class_<PySetTheory>(M, "SetTheory");
  PySetTheoryCls.def(py::init<>())
      .def("addFieldExpander", &PySetTheory::addFieldExpander)
      .def("addExpander",
           [](PySetTheory &Self, py::object ExpanderOrType, py::args CtorArgs,
              py::kwargs CtorKwargs) {
             if (py::isinstance<py::str>(ExpanderOrType))
               py::pybind11_fail(
                   "addExpander(): explicit class-name argument is not "
                   "supported; use expander __name__ inference");

             py::object ProbeInstance = ExpanderOrType;
             if (PyType_Check(ExpanderOrType.ptr())) {
               if (CtorKwargs && py::len(CtorKwargs) > 0)
                 ProbeInstance = ExpanderOrType(*CtorArgs, **CtorKwargs);
               else
                 ProbeInstance = ExpanderOrType(*CtorArgs);
             } else if (py::len(CtorArgs) > 0 ||
                        (CtorKwargs && py::len(CtorKwargs) > 0)) {
               py::pybind11_fail(
                   "addExpander(): constructor args are only valid when passing "
                   "an Expander class/type");
             }

             std::string const ClassName =
                 PySetTheory::inferExpanderName(ExpanderOrType, ProbeInstance);
             Self.addExpander(ClassName, std::move(ExpanderOrType), CtorArgs,
                              CtorKwargs);
           })
      .def("expand", &PySetTheory::expand);

  auto PyExpanderCls =
      py::class_<SetTheory::Expander, PyExpander,
                 std::shared_ptr<SetTheory::Expander>>(M, "Expander");
  PyExpanderCls.def(py::init<>())
      .def("expand", [](SetTheory::Expander &Self, PySetTheory &ST, Record *Rec) {
        SetTheory::RecSet Elts;
        Self.expand(ST.get(), Rec, Elts);
        return Elts.takeVector();
      });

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
