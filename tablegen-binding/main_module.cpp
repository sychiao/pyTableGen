#include "BindImpl.h"
#include "BindComponent.h"
#include "BindType.h"
#include "TGParser.h"
#include "llvm/TableGen/SetTheory.h"
#include <llvm/TableGen/Parser.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl_bind.h>

using namespace llvm;

std::string getLLVMSourceRoot();

RecordKeeper *_ParseTableGen(std::string InputFileName,
                             std::vector<std::string> IncludeDirs,
                             std::vector<std::string> Macros) {
  RecordKeeper *records = new RecordKeeper();
  auto srcMgr = SourceMgr();
  ErrorOr<std::unique_ptr<MemoryBuffer>> FileOrErr =
      MemoryBuffer::getFile(InputFileName);

  if (FileOrErr.getError()) {
    return nullptr;
  }

  srcMgr.AddNewSourceBuffer(std::move(*FileOrErr), SMLoc());
  srcMgr.setIncludeDirs(IncludeDirs);
  if (TableGenParseFile(srcMgr, *records, Macros))
    return nullptr;
  /*
  TGParser Parser(srcMgr, Macros, *records);
  if (Parser.ParseFile()) return nullptr;
  */

  return records;
}

RecordKeeper *ParseTableGen(std::string InputFileName) {
  return _ParseTableGen(InputFileName, std::vector<std::string>(),
                        std::vector<std::string>());
}

RecordKeeper *ParseTableGen(std::string InputFileName,
                            std::vector<std::string> IncludeDirs) {
  return _ParseTableGen(InputFileName, IncludeDirs, std::vector<std::string>());
}

RecordKeeper *ParseTableGen(std::string InputFileName,
                            std::vector<std::string> IncludeDirs,
                            std::vector<std::string> macros) {
  return _ParseTableGen(InputFileName, IncludeDirs, macros);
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
    py::gil_scoped_acquire gil;
    py::object result = Callback(
        PySetTheory::borrowed(&ST),
        py::cast(Rec, py::return_value_policy::reference));

    if (result.is_none())
      return;
    for (py::handle item : result)
      Elts.insert(item.cast<Record *>());
  }

private:
  py::object Callback;
};

std::string PySetTheory::inferExpanderName(py::object ExpanderOrType,
                                           py::object Instance) {
  py::gil_scoped_acquire gil;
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
  py::gil_scoped_acquire gil;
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
    py::gil_scoped_acquire gil;
    py::function override =
        py::get_override(static_cast<const SetTheory::Expander *>(this),
                         "expand");
    if (!override)
      py::pybind11_fail("Tried to call pure virtual function \"Expander.expand\"");

    py::object result = override(PySetTheory::borrowed(&ST),
                                 py::cast(Rec, py::return_value_policy::reference));
    if (result.is_none())
      return;

    for (py::handle item : result)
      Elts.insert(item.cast<Record *>());
  };
};

PYBIND11_MODULE(binding, m) {
  m.attr("__name__") = "tablegen.binding";
  m.doc() = "pybind11 example plugin";

  /* for pybind11-stubgen we need define class first then define method*/
  BindingRegistry Registry(m);

  Registry.declare_component<pyRecordKeeperClass>("RecordKeeper");
  Registry.declare_component<pyRecordClass>("Record");
  Registry.declare_component<pyRecordValClass>("RecordVal");
  Registry.declare_component<pySMLocClass>("SMLoc");
  Registry.declare_component<pySMRangeClass>("SMRange");

  Registry.declare_component<pyRecTyKindEnum>("RecTyKind");
  Registry.declare_component<pyRecTyClass>("RecTy");
  Registry.declare_component<pyBitRecTyClass>("BitRecTy");
  Registry.declare_component<pyBitsRecTyClass>("BitsRecTy");
  Registry.declare_component<pyDagRecTyClass>("DagRecTy");
  Registry.declare_component<pyIntRecTyClass>("IntRecTy");
  Registry.declare_component<pyListRecTyClass>("ListRecTy");
  Registry.declare_component<pyRecordRecTyClass>("RecordRecTy");
  Registry.declare_component<pyStringRecTyClass>("StringRecTy");

  Registry.declare_component<pyInitKindEnum>("InitKind");
  Registry.declare_component<pyBinaryOpEnum>("BinaryOp");
  Registry.declare_component<pyUnaryOpEnum>("UnaryOp");
  Registry.declare_component<pyStringFormatEnum>("StringFormat");
  Registry.declare_component<pyInitClass>("Init");
  Registry.declare_component<pyTypedInitClass>("TypedInit");
  Registry.declare_component<pyUnsetInitClass>("UnsetInit");
  Registry.declare_component<pyBitInitClass>("BitInit");
  Registry.declare_component<pyBitsInitClass>("BitsInit");
  Registry.declare_component<pyIntInitClass>("IntInit");
  Registry.declare_component<pyStringInitClass>("StringInit");
  Registry.declare_component<pyListInitClass>("ListInit");
  Registry.declare_component<pyDagInitClass>("DagInit");
  Registry.declare_component<pyOpInitClass>("OpInit");
  Registry.declare_component<pyBinOpInitClass>("BinOpInit");
  Registry.declare_component<pyUnOpInitClass>("UnOpInit");
  Registry.declare_component<pyTernOpInitClass>("TernOpInit");
  Registry.declare_component<pyDefInitClass>("DefInit");
  Registry.declare_component<pyVarInitClass>("VarInit");
  Registry.declare_component<pyVarBitInitClass>("VarBitInit");

  auto PySetTheoryCls = py::class_<PySetTheory>(m, "SetTheory");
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

             std::string ClassName =
                 PySetTheory::inferExpanderName(ExpanderOrType, ProbeInstance);
             Self.addExpander(ClassName, std::move(ExpanderOrType), CtorArgs,
                              CtorKwargs);
           })
      .def("expand", &PySetTheory::expand);

  auto PyExpanderCls =
      py::class_<SetTheory::Expander, PyExpander,
                 std::shared_ptr<SetTheory::Expander>>(m, "Expander");
  PyExpanderCls.def(py::init<>())
      .def("expand", [](SetTheory::Expander &Self, PySetTheory &ST, Record *Rec) {
        SetTheory::RecSet Elts;
        Self.expand(ST.get(), Rec, Elts);
        return Elts.takeVector();
      });

  /*define method*/
  py::bind_vector<std::vector<std::string>>(m, "StringVector");
  py::implicitly_convertible<py::iterable, std::vector<std::string>>();
  py::bind_vector<RecordVector>(m, "RecordVector");
  py::bind_vector<RecordValVector>(m, "RecordValVector");
  py::bind_vector<SMLocVector>(m, "SMLocVector");
  py::bind_map<RecordMap>(m, "RecordMap");
  py::bind_vector<InitVector>(m, "InitVector");
  py::bind_vector<StringInitVector>(m, "StringInitVector");
  py::bind_vector<SuperClassVector>(m, "SuperClassVector");
  Registry.define_methods();

  m.def("getLLVMSourceLoc", &getLLVMSourceRoot);
  m.def("ParseTableGen", py::overload_cast<std::string>(&ParseTableGen));
  m.def(
      "ParseTableGen",
      py::overload_cast<std::string, std::vector<std::string>>(&ParseTableGen));
  m.def("ParseTableGen",
        py::overload_cast<std::string, std::vector<std::string>,
                          std::vector<std::string>>(&ParseTableGen));
}
