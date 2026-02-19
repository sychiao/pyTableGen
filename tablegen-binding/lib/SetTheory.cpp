#include "BindImpl.h"
#include "BindSetTheory.h"

#include <memory>
#include <object.h>
#include <pybind11/cast.h>
#include <pybind11/gil.h>
#include <pybind11/pytypes.h>
#include <string>

using namespace llvm;

namespace {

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

} // namespace

PySetTheory::PySetTheory() : Owned(std::make_shared<SetTheory>()), ST(Owned.get()) {}

PySetTheory PySetTheory::borrowed(SetTheory *S) { return PySetTheory(S); }

py::object PySetTheory::expand(Record *Set) const {
  const SetTheory::RecVec *Result = ST->expand(Set);
  if (!Result)
    return py::none();
  return py::cast(*Result);
}

void PySetTheory::addFieldExpander(const std::string &ClassName,
                                   const std::string &FieldName) const {
  ST->addFieldExpander(ClassName, FieldName);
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

SetTheory &PySetTheory::get() const { return *ST; }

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

PySetTheory::PySetTheory(SetTheory *S) : ST(S) {}

void PyExpander::anchor() {}

void PyExpander::expand(SetTheory &ST, Record *Rec, SetTheory::RecSet &Elts) {
  py::gil_scoped_acquire const Gil;
  py::function const Override =
      py::get_override(static_cast<const SetTheory::Expander *>(this), "expand");
  if (!Override)
    py::pybind11_fail("Tried to call pure virtual function \"Expander.expand\"");

  py::object const Result =
      Override(PySetTheory::borrowed(&ST),
               py::cast(Rec, py::return_value_policy::reference));
  if (Result.is_none())
    return;

  for (py::handle const Item : Result)
    Elts.insert(Item.cast<Record *>());
}

template <>
void Component<PySetTheoryClass>::define(PySetTheoryClass &Cls) {
  Cls.def(py::init<>())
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
}

template <>
void Component<PyExpanderClass>::define(PyExpanderClass &Cls) {
  Cls.def(py::init<>())
      .def("expand", [](SetTheory::Expander &Self, PySetTheory &ST, Record *Rec) {
        SetTheory::RecSet Elts;
        Self.expand(ST.get(), Rec, Elts);
        return Elts.takeVector();
      });
}
