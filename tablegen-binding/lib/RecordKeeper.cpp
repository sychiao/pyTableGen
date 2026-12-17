#include "Containers.h"
#include <atomic>
namespace tg {
static std::atomic<uint64_t> ConstructedRecordId{0};
static RecordView constructRecord(Owner C, RecordView Prototype,
                                  py::dict ArgMap) {
  auto &Self = C->Records;
  auto &Proto = *Prototype.Ptr;
  if (!Proto.isClass())
    throw py::value_error("ConstructRecord expects a class Record as proto");
  if (&Proto.getRecords() != &Self)
    throw py::value_error("Proto must belong to this RecordKeeper");

  auto ResolveTemplateArg = [&](StringRef FullName) -> Init * {
    std::string FullKey = FullName.str();
    py::object Key = py::cast(FullKey);
    if (!ArgMap.contains(Key)) {
      size_t LastColon = FullKey.rfind(':');
      if (LastColon != std::string::npos && LastColon + 1 < FullKey.size())
        Key = py::cast(FullKey.substr(LastColon + 1));
    }
    if (!ArgMap.contains(Key))
      throw py::value_error(("Missing template arg: " + FullKey).c_str());
    auto V = ArgMap[Key].cast<View<Init>>();
    if (V.Ctx != C)
      throw py::value_error("Foreign template argument");
    return const_cast<Init *>(V.Ptr);
  };

  uint64_t Id = ConstructedRecordId.fetch_add(1, std::memory_order_relaxed);
  std::string RecordName = "__binding_construct_" + std::to_string(Id);
  auto NewRecord = std::make_unique<Record>(RecordName, Proto.getLoc(), Self);
  Record *Constructed = NewRecord.get();

#if LLVM_VERSION_MAJOR >= 21
  Constructed->addDirectSuperClass(&Proto, SMRange());
#else
  for (const auto &SuperClass : Proto.getSuperClasses())
    Constructed->addSuperClass(SuperClass.first, SuperClass.second);

  Constructed->addSuperClass(Self.getClass(Proto.getName()), SMRange());
#endif
  bool HasTemplateArg = false;
  for (RecordVal RV : Proto.getValues()) {
    if (RV.isTemplateArg()) {
      HasTemplateArg = true;
      if (RV.setValue(ResolveTemplateArg(RV.getName())))
        throw py::value_error(
            ("Failed to set template arg: " + RV.getName().str()).c_str());
    }

    // Skip fields already present in the destination Record, such as NAME.
    if (Constructed->getValue(RV.getNameInit()))
      continue;

    Constructed->addValue(RV);
  }

  if (!HasTemplateArg)
    throw py::value_error("Proto class does not define template arguments");

  RecordResolver Resolver(*Constructed);
  Constructed->resolveReferences(Resolver);

  C->Instances.push_back(std::move(NewRecord));
  return RecordView(C, Constructed);
}

static RecordVector derived(Owner C, const StringVector &Names) {
  if (Names.empty())
    throw py::value_error("Expected at least one class name");
  std::vector<StringRef> Refs;
  for (auto &Name : Names) {
    if (!C->Records.getClass(Name))
      throw py::key_error(Name);
    Refs.push_back(Name);
  }
  RecordVector Out;
  for (auto *D : C->Records.getAllDerivedDefinitions(Refs))
    Out.emplace_back(C, D);
  return Out;
}
void bindKeeper(py::module_ &M) {
  py::class_<Context, Owner>(M, "RecordKeeper")
      .def(py::init<>())
      .def("getInputFilename",
           [](Owner C) {
             return StringRef(C->Records.getInputFilename()).str();
           })
      .def("getGlobal",
           [](Owner C, std::string Name) {
             return wrap(C, C->Records.getGlobal(Name));
           })
      .def("getGlobals",
           [](Owner C) {
             py::dict D;
             for (auto &[Name, I] : C->Records.getGlobals())
               D[py::str(Name)] = wrap(C, I);
             return D;
           })
      .def("getAllDerivedDefinitionsIfDefined",
           [](Owner C, std::string Name) {
             return C->Records.getClass(Name) ? derived(C, {Name})
                                              : RecordVector{};
           })
      .def("getClasses",
           [](Owner C) {
             RecordMap Out;
             for (auto &KV : C->Records.getClasses())
               Out.emplace(KV.first, RecordView(C, KV.second.get()));
             return Out;
           })
      .def("getDefs",
           [](Owner C) {
             RecordMap Out;
             for (auto &KV : C->Records.getDefs())
               Out.emplace(KV.first, RecordView(C, KV.second.get()));
             return Out;
           })
      .def(
          "getClass",
          [](Owner C, std::string Name) {
            return wrap(C, C->Records.getClass(Name));
          },
          py::arg("Name"))
      .def(
          "getDef",
          [](Owner C, std::string Name) {
            return wrap(C, C->Records.getDef(Name));
          },
          py::arg("Name"))
      .def(
          "getAllDerivedDefinitions",
          [](Owner C, std::string Name) { return derived(C, {Name}); },
          py::arg("ClassName"))
      .def("getAllDerivedDefinitions", &derived, py::arg("ClassNames"))
      .def("getAllDerivedDefinitions",
           [](Owner C, py::args Args) {
             StringVector Names;
             for (auto Item : Args)
               Names.push_back(Item.cast<std::string>());
             return derived(C, Names);
           })
      .def("ConstructRecord", &constructRecord, py::arg("Proto"),
           py::arg("TemplateArgs"));
}
} // namespace tg
