#include "Containers.h"
#include <pybind11/stl.h>
namespace tg {
using R = RecordView;
static void ancestors(R V, SuperClassVector &Out) {
#if LLVM_VERSION_MAJOR >= 21
  for (auto [P, Loc] : V->getDirectSuperClasses()) {
    ancestors(R(V.Ctx, P), Out);
#else
  for (auto [P, Loc] : V->getSuperClasses()) {
#endif
    Out.emplace_back(R(V.Ctx, P), Range{V.Ctx, Loc});
  }
}
static const RecordVal &field(R V, const std::string &Name) {
  auto *F = V->getValue(Name);
  if (!F)
    throw py::key_error(Name);
  return *F;
}
template <class T> static auto *as(R V, const std::string &Name) {
  auto *P = dyn_cast_or_null<T>(field(V, Name).getValue());
  if (!P)
    throw py::type_error(Name);
  return P;
}
static SMLocVector locations(Owner C, ArrayRef<SMLoc> Locs) {
  SMLocVector Out;
  for (auto Loc : Locs)
    Out.push_back({C, Loc});
  return Out;
}
void bindRecords(py::module_ &M) {
  py::class_<Location>(M, "SMLoc")
      .def("isValid", [](Location L) { return L.Value.isValid(); })
      .def("getPointer", [](Location L) {
        if (!L.Value.isValid())
          throw py::value_error("Invalid source location");
        return std::string(L.Value.getPointer());
      });
  py::class_<Range>(M, "SMRange");
  py::class_<Field>(M, "RecordVal")
      .def("getName", [](Field F) { return F->getName().str(); })
      .def("getTypeName", [](Field F) { return F->getType()->getAsString(); })
      .def("getType", [](Field F) { return wrap(F.Ctx, F->getType()); })
      .def("getNameInit", [](Field F) { return wrap(F.Ctx, F->getNameInit()); })
      .def("getValue", [](Field F) { return wrap(F.Ctx, F->getValue()); })
      .def("isTemplateArg", [](Field F) { return F->isTemplateArg(); })
      .def("isUsed", [](Field F) { return F->isUsed(); });
  py::class_<R>(M, "Record")
      .def("getID", [](R V) { return V->getID(); })
      .def("getNameInit", [](R V) { return wrap(V.Ctx, V->getNameInit()); })
      .def("getDefInit",
           [](R V) {
             return wrap(V.Ctx, const_cast<Record *>(V.Ptr)->getDefInit());
           })
      .def("getName", [](R V) { return V->getName().str(); })
      .def("getValues",
           [](R V) {
             RecordValVector Out;
             for (auto &F : V->getValues())
               Out.emplace_back(V.Ctx, &F);
             return Out;
           })
      .def("getLoc", [](R V) { return locations(V.Ctx, V->getLoc()); })
      .def("getForwardDeclarationLocs",
           [](R V) { return locations(V.Ctx, V->getForwardDeclarationLocs()); })
      .def("getTemplateArgs",
           [](R V) {
             InitVector Out;
             for (auto *I : V->getTemplateArgs())
               Out.push_back(wrap(V.Ctx, I));
             return Out;
           })
      .def(
          "isTemplateArg",
          [](R V, View<Init> I) {
            return V->isTemplateArg(const_cast<Init *>(I.Ptr));
          },
          py::arg("Name"))
      .def("getSuperClasses",
           [](R V) {
             SuperClassVector Out;
             ancestors(V, Out);
             return Out;
           })
      .def("getType",
           [](R V) {
             return wrap(V.Ctx, const_cast<Record *>(V.Ptr)->getType());
           })
      .def("getRecords", [](R V) { return V.Ctx; })
      .def("isAnonymous", [](R V) { return V->isAnonymous(); })
      .def(
          "getValueInit",
          [](R V, std::string N) {
            return wrap(V.Ctx, field(V, N).getValue());
          },
          py::arg("FieldName"))
      .def(
          "getValue",
          [](R V, std::string N) -> py::object {
            auto *F = V->getValue(N);
            return F ? py::cast(Field(V.Ctx, F)) : py::none();
          },
          py::arg("Name"))
      .def(
          "isValueUnset",
          [](R V, std::string N) {
            return isa<UnsetInit>(field(V, N).getValue());
          },
          py::arg("FieldName"))
      .def(
          "isSubClassOf",
          [](R V, R Other) { return V->isSubClassOf(Other.Ptr); }, py::arg("R"))
      .def(
          "isSubClassOf", [](R V, std::string N) { return V->isSubClassOf(N); },
          py::arg("Name"))
      .def(
          "getFieldLoc",
          [](R V, std::string N) {
            return Location{V.Ctx, field(V, N).getLoc()};
          },
          py::arg("FieldName"))
      .def(
          "getValueAsString",
          [](R V, std::string N) {
            return as<StringInit>(V, N)->getValue().str();
          },
          py::arg("FieldName"))
      .def(
          "getValueAsBitsInit",
          [](R V, std::string N) { return wrap(V.Ctx, as<BitsInit>(V, N)); },
          py::arg("FieldName"))
      .def(
          "getValueAsListInit",
          [](R V, std::string N) { return wrap(V.Ctx, as<ListInit>(V, N)); },
          py::arg("FieldName"))
      .def_property_readonly("isClass", [](R V) { return V->isClass(); });
}
} // namespace tg
