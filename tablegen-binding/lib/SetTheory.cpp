#include "Containers.h"
#include "Expander.h"
namespace tg {
struct Expander {};
struct Theory {
  Theory() = default;
  Theory(const Theory &) = delete;
  Owner Ctx;
  Set ST;
  py::object expand(const RecordView &R) {
    if (Ctx && Ctx != R.Ctx)
      throw py::value_error("SetTheory cannot mix RecordKeepers");
    Ctx = R.Ctx;
    auto *Result = ST.expand(const_cast<Member>(R.Ptr));
    if (!Result)
      return py::none();
    RecordVector Out;
    for (auto *Item : *Result)
      Out.emplace_back(Ctx, Item);
    return py::cast(std::move(Out));
  }
  void add(py::object Obj, py::args Args, py::kwargs Kw) {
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
    install(
        ST, Name.cast<std::string>(), [this, Obj](Member R, Set::RecSet &Out) {
          auto Result = Obj(py::cast(this, py::return_value_policy::reference),
                            RecordView(Ctx, R));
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
  py::class_<Theory>(M, "SetTheory")
      .def(py::init<>())
      .def("expand", &Theory::expand)
      .def("addExpander", &Theory::add)
      .def("addFieldExpander",
           [](Theory &T, std::string Name, std::string FieldName) {
             T.ST.addFieldExpander(Name, FieldName);
           });
}
} // namespace tg
