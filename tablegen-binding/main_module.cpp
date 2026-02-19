#include "BindImpl.h"
#include "BindInit.h"
#include "BindRecTy.h"
#include "BindRecord.h"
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
  _RecordBindingImpl RecordBindingImpl(m);
  _RecTyBindingImpl RecTyBinding(m);
  _InitBindingImpl InitBinding(m);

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
  def_Type(m);
  RecordBindingImpl.def();
  RecTyBinding.def();
  InitBinding.def();

  m.def("getLLVMSourceLoc", &getLLVMSourceRoot);
  m.def("ParseTableGen", py::overload_cast<std::string>(&ParseTableGen));
  m.def(
      "ParseTableGen",
      py::overload_cast<std::string, std::vector<std::string>>(&ParseTableGen));
  m.def("ParseTableGen",
        py::overload_cast<std::string, std::vector<std::string>,
                          std::vector<std::string>>(&ParseTableGen));
}
