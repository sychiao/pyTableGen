#include "Containers.h"
#include <llvm/Support/MemoryBuffer.h>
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

static unsigned buffer(const Location &L) {
  auto ID =
      L.Value.isValid() ? L.Ctx->Sources.FindBufferContainingLoc(L.Value) : 0;
  if (!ID)
    throw py::value_error("Location has no source buffer");
  return ID;
}
static py::list references(Owner C, ArrayRef<SMRange> Ranges) {
  py::list Result;
  for (auto Loc : Ranges)
    Result.append(Range{C, Loc});
  return Result;
}
static bool absent(R V, const std::string &N) {
  auto *F = V->getValue(N);
  return !F || !F->getValue() || isa<UnsetInit>(F->getValue());
}
// LLVM typed accessors can terminate the process on malformed input.
template <class T, class Convert>
static py::list listOf(R V, const std::string &Name, Convert Fn) {
  auto *List = as<ListInit>(V, Name);
  py::list Out;
  for (unsigned I = 0; I < List->size(); ++I) {
    auto *Item = dyn_cast<T>(List->getElement(I));
    if (!Item)
      throw py::type_error(Name + "[" + std::to_string(I) + "]");
    Out.append(Fn(Item));
  }
  return Out;
}
void bindRecords(py::module_ &M) {
  py::class_<Location>(M, "SMLoc")
      .def_property_readonly("filename",
                             [](Location L) {
                               return L.Ctx->Sources.getMemoryBuffer(buffer(L))
                                   ->getBufferIdentifier()
                                   .str();
                             })
      .def_property_readonly(
          "line",
          [](Location L) {
            auto ID = buffer(L);
            auto Line = L.Ctx->Sources.getLineAndColumn(L.Value, ID).first;
            return ID == L.Ctx->Sources.getMainFileID() &&
                           Line > L.Ctx->MacroLines
                       ? Line - L.Ctx->MacroLines
                       : Line;
          })
      .def_property_readonly(
          "column",
          [](Location L) {
            return L.Ctx->Sources.getLineAndColumn(L.Value, buffer(L)).second;
          })
      .def("isValid", [](Location L) { return L.Value.isValid(); })
      .def("getPointer", [](Location L) {
        if (!L.Value.isValid())
          throw py::value_error("Invalid source location");
        return std::string(L.Value.getPointer());
      });
  py::class_<Range>(M, "SMRange")
      .def_property_readonly(
          "start", [](Range X) { return Location{X.Ctx, X.Value.Start}; })
      .def_property_readonly(
          "end", [](Range X) { return Location{X.Ctx, X.Value.End}; });
  py::class_<Field>(M, "RecordVal")
      .def("getRecordKeeper", [](Field F) { return F.Ctx; })
      .def("getLoc", [](Field F) { return Location{F.Ctx, F->getLoc()}; })
      .def("getPrintType", [](Field F) { return F->getPrintType(); })
      .def("isNonconcreteOK", [](Field F) { return F->isNonconcreteOK(); })
      .def("getReferenceLocs",
           [](Field F) { return references(F.Ctx, F->getReferenceLocs()); })
      .def("getNameInitAsString",
           [](Field F) { return F->getNameInitAsString(); })
      .def("getName", [](Field F) { return F->getName().str(); })
      .def("getTypeName", [](Field F) { return F->getType()->getAsString(); })
      .def("getType", [](Field F) { return wrap(F.Ctx, F->getType()); })
      .def("getNameInit", [](Field F) { return wrap(F.Ctx, F->getNameInit()); })
      .def("getValue", [](Field F) { return wrap(F.Ctx, F->getValue()); })
      .def("isTemplateArg", [](Field F) { return F->isTemplateArg(); })
      .def("isUsed", [](Field F) { return F->isUsed(); });
  py::class_<R>(M, "Record")
      .def(py::init(&instantiate))
      .def("__call__", &instantiate)
      .def("_construction",
           [](R V) -> py::object {
             auto It = V.Ctx->Constructions.find(V.Ptr);
             if (It == V.Ctx->Constructions.end())
               return py::none();
             py::list Args;
             for (auto &[Name, I] : It->second.Arguments)
               Args.append(py::make_tuple(Name, wrap(V.Ctx, I)));
             return py::make_tuple(RecordView(V.Ctx, It->second.Prototype),
                                   py::tuple(Args));
           })
      .def("getNameInitAsString", [](R V) { return V->getNameInitAsString(); })
      .def("getReferenceLocs",
           [](R V) { return references(V.Ctx, V->getReferenceLocs()); })
      .def("getDirectSuperClasses",
           [](R V) {
             RecordVector Out;
#if LLVM_VERSION_MAJOR >= 21
             for (auto &SC : V->getDirectSuperClasses())
               Out.emplace_back(V.Ctx, SC.first);
#else
 SmallVector<Record*,4> Direct;
 V->getDirectSuperClasses(Direct);
 for(auto *SC:llvm::reverse(Direct))Out.emplace_back(V.Ctx,SC);
#endif
             return Out;
           })
      .def("hasDirectSuperClass",
           [](R V, R Parent) { return V->hasDirectSuperClass(Parent.Ptr); })
      .def("getAssertions",
           [](R V) {
             py::list Out;
             for (auto &A : V->getAssertions())
               Out.append(py::make_tuple(Location{V.Ctx, A.Loc},
                                         wrap(V.Ctx, A.Condition),
                                         wrap(V.Ctx, A.Message)));
             return Out;
           })
      .def("isMultiClass",
           [](R V) {
#if LLVM_VERSION_MAJOR >= 21
             return V->isMultiClass();
#else
 return false;
#endif
           })
      .def("getDumps",
           [](R V) {
             py::list Out;
#if LLVM_VERSION_MAJOR >= 21
             for (auto &A : V->getDumps())
               Out.append(py::make_tuple(Location{V.Ctx, A.Loc},
                                         wrap(V.Ctx, A.Message)));
#endif
             return Out;
           })
      .def("getValueAsInt",
           [](R V, std::string N) { return as<IntInit>(V, N)->getValue(); })
      .def("getValueAsBit",
           [](R V, std::string N) { return as<BitInit>(V, N)->getValue(); })
      .def("getValueAsBitOrUnset",
           [](R V, std::string N) -> py::object {
             if (isa<UnsetInit>(field(V, N).getValue()))
               return py::none();
             return py::bool_(as<BitInit>(V, N)->getValue());
           })
      .def("getValueAsDag",
           [](R V, std::string N) { return wrap(V.Ctx, as<DagInit>(V, N)); })
      .def("getValueAsDef",
           [](R V, std::string N) {
             return wrap(V.Ctx, as<DefInit>(V, N)->getDef());
           })
      .def("getValueAsOptionalDef",
           [](R V, std::string N) {
             return absent(V, N) ? py::none()
                                 : wrap(V.Ctx, as<DefInit>(V, N)->getDef());
           })
      .def("getValueAsOptionalString",
           [](R V, std::string N) -> py::object {
             if (absent(V, N))
               return py::none();
             return py::str(as<StringInit>(V, N)->getValue().str());
           })
      .def("getValueAsListOfDefs",
           [](R V, std::string N) {
             return listOf<DefInit>(
                 V, N, [&](auto *D) { return wrap(V.Ctx, D->getDef()); });
           })
      .def("getValueAsListOfStrings",
           [](R V, std::string N) {
             return listOf<StringInit>(
                 V, N, [](auto *S) { return S->getValue().str(); });
           })
      .def("getValueAsListOfInts",
           [](R V, std::string N) {
             return listOf<IntInit>(V, N,
                                    [](auto *I) { return I->getValue(); });
           })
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
