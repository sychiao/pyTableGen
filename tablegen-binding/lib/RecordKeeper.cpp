#include "Containers.h"
#include <atomic>
namespace tg {
static std::atomic<uint64_t> ConstructedRecordId{0};
#if LLVM_VERSION_MAJOR >= 21
using Input = const Init;
#else
using Input = Init;
#endif
static Input *convert(const Owner &C, py::handle Value, const RecTy *Type) {
  const Init *I = nullptr;
  if (py::isinstance<RecordView>(Value)) {
    auto R = Value.cast<RecordView>();
    if (R.Ctx != C)
      throw py::value_error("Foreign template argument");
    if (R->isClass())
      throw py::type_error("Expected a def");
    I = const_cast<Record *>(R.Ptr)->getDefInit();
  } else if (py::isinstance<View<Init>>(Value)) {
    auto V = Value.cast<View<Init>>();
    if (V.Ctx != C)
      throw py::value_error("Foreign template argument");
    I = V.Ptr;
  } else if (py::isinstance<py::str>(Value))
    I = StringInit::get(C->Records, Value.cast<std::string>());
  else if (py::isinstance<py::bool_>(Value))
    I = BitInit::get(C->Records, Value.cast<bool>());
  else if (py::isinstance<py::int_>(Value))
    I = IntInit::get(C->Records, Value.cast<int64_t>());
  else if (auto *List = dyn_cast<ListRecTy>(Type);
           List && (py::isinstance<py::list>(Value) ||
                    py::isinstance<py::tuple>(Value))) {
    std::vector<Input *> Elements;
    for (auto Item : Value)
      Elements.push_back(convert(C, Item, List->getElementType()));
    return ListInit::get(Elements, const_cast<RecTy *>(List->getElementType()));
  }
  if (I)
    if (auto *Result = I->convertInitializerTo(const_cast<RecTy *>(Type)))
      return Result;
  throw py::type_error("Expected " + Type->getAsString());
}

static RecordView constructRecord(Owner C, RecordView Prototype,
                                  py::dict ArgMap) {
  auto &Self = C->Records;
  auto &Proto = *Prototype.Ptr;
  if (!Proto.isClass())
    throw py::value_error("ConstructRecord expects a class Record as proto");
  if (&Proto.getRecords() != &Self)
    throw py::value_error("Proto must belong to this RecordKeeper");

  Construction Info{&Proto, {}};
  py::dict Values(ArgMap.attr("copy")());
  std::map<std::string, const Init *> Bound;
  for (auto *Arg : Proto.getTemplateArgs()) {
    auto Full = Arg->getAsUnquotedString();
    auto Short = Full.substr(Full.rfind(':') + 1);
    py::str Key(Values.contains(Full.c_str()) ? Full : Short);
    auto *Field = Proto.getValue(Arg);
    if (!Values.contains(Key)) {
      if (!Field->getValue() || !Field->getValue()->isComplete())
        throw py::type_error("Missing template arg: " + Short);
      continue;
    }
    auto *I = convert(C, Values.attr("pop")(Key), Field->getType());
    Bound[Full] = I;
    Info.Arguments.emplace_back(Short, I);
  }
  if (!Values.empty())
    throw py::type_error("Unknown or duplicate template argument");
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
  for (RecordVal RV : Proto.getValues()) {
    auto It = Bound.find(RV.getName().str());
    if (It != Bound.end() && RV.setValue(const_cast<Init *>(It->second)))
      throw py::type_error("Invalid template argument: " + RV.getName().str());
    // Skip fields already present in the destination Record, such as NAME.
    if (Constructed->getValue(RV.getNameInit()))
      continue;

    Constructed->addValue(RV);
  }

  RecordResolver Resolver(*Constructed);
  Constructed->resolveReferences(Resolver);

  C->Instances.push_back(std::move(NewRecord));
  C->Constructions.emplace(Constructed, std::move(Info));
  return RecordView(C, Constructed);
}

RecordView instantiate(RecordView Proto, py::args Args, py::kwargs Kw) {
  if (!Proto->isClass())
    throw py::type_error("Only TableGen classes are callable");
  auto Params = Proto->getTemplateArgs();
  if (Args.size() > Params.size())
    throw py::type_error("Too many template arguments");
  py::dict Values(Kw.attr("copy")());
  for (size_t Index = 0; Index < Args.size(); ++Index) {
    auto Full = Params[Index]->getAsUnquotedString();
    if (Values.contains(Full.c_str()))
      throw py::type_error("Duplicate argument");
    Values[py::str(Full)] = Args[Index];
  }
  return constructRecord(Proto.Ctx, Proto, Values);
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
