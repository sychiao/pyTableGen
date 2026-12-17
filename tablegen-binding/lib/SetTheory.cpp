#include "Containers.h"
#include "Expander.h"
#include <llvm/Support/SaveAndRestore.h>
namespace tg {
struct Expander {};
struct Theory {
  Theory() = default;
  Theory(const Theory &) = delete;
  Owner Ctx;
  Set ST;
  bool Expanding = false;
  void checkRegistration() const {
    if (Expanding)
      throw py::value_error("Cannot replace an expander during expansion");
  }
  py::object expand(const RecordView &R) {
    if (Ctx && Ctx != R.Ctx)
      throw py::value_error("SetTheory cannot mix RecordKeepers");
    Ctx = R.Ctx;
    llvm::SaveAndRestore<bool> Guard(Expanding, true);
    auto *Result = ST.expand(const_cast<Member>(R.Ptr));
    if (!Result)
      return py::none();
    RecordVector Out;
    for (auto *Item : *Result)
      Out.emplace_back(Ctx, Item);
    return py::cast(std::move(Out));
  }
  void add(py::object Obj, py::args Args, py::kwargs Kw) {
    checkRegistration();
    if (py::isinstance<py::str>(Obj))
      throw std::runtime_error("Expected expander");
    auto Name = py::str(py::hasattr(Obj, "__name__")
                            ? Obj.attr("__name__")
                            : Obj.attr("__class__").attr("__name__"));
    if (PyType_Check(Obj.ptr()))
      Obj = Obj(*Args, **Kw);
    else if (Args.size() || Kw.size())
      throw std::runtime_error(
          "Constructor arguments require an expander class");
    if (py::hasattr(Obj, "expand"))
      Obj = Obj.attr("expand");
    if (!PyCallable_Check(Obj.ptr()))
      throw std::runtime_error("Expected a callable");
    // Keep the Python callback in a GC-visible dictionary. A closure may
    // retain the SetTheory object itself.
    auto Self = py::cast(this, py::return_value_policy::reference);
    auto Key = "_expander_" + Name.cast<std::string>();
    Self.attr(Key.c_str()) = Obj;
    install(ST, Name.cast<std::string>(),
            [this, Key](Member R, Set::RecSet &Out) {
              auto Self = py::cast(this, py::return_value_policy::reference);
              auto Result = Self.attr(Key.c_str())(Self, RecordView(Ctx, R));
              if (Result.is_none())
                return;
              for (auto Item : Result) {
                auto V = Item.cast<RecordView>();
                if (V.Ctx != Ctx)
                  throw py::value_error("Foreign record");
                Out.insert(const_cast<Member>(V.Ptr));
              }
            });
  }
};
void bindSets(py::module_ &M) {
  py::class_<Expander>(M, "Expander")
      .def(py::init<>())
      .def("expand", [](Expander &, Theory &, RecordView) {
        throw py::type_error("Override expand");
      });
  py::class_<Theory>(M, "SetTheory", py::dynamic_attr())
      .def(py::init<>())
      .def("expand", &Theory::expand)
      .def("addExpander", &Theory::add)
      .def("addFieldExpander",
           [](Theory &T, std::string Name, std::string FieldName) {
             T.checkRegistration();
             T.ST.addFieldExpander(Name, FieldName);
           });
}
} // namespace tg
