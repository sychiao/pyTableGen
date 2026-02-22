#include <map>
#include <functional>
#include <atomic>
#include <pybind11/detail/common.h>
#include <pybind11/cast.h>
#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>
#include "llvm/ADT/ArrayRef.h"
#include "llvm/TableGen/Main.h"
#include "llvm/TableGen/Record.h"

#include "BindImpl.h"

#include <vector>
#include <string>

namespace py = pybind11;
using namespace llvm;

namespace {

std::vector<Record *> getAllDerivedDefinitions(RecordKeeper &Self,
                                               std::vector<std::string> &ClassNames);
Record *constructRecord(RecordKeeper &Self, Record &Proto, py::dict ArgMap);

std::atomic<uint64_t> ConstructedRecordId{0};

std::map<std::string, Record *, std::less<>>
getClasses(llvm::RecordKeeper &Self) {
  std::map<std::string, Record *, std::less<>> Ret;
  for (const auto &KV : Self.getClasses())
    Ret[KV.first] = KV.second.get();
  return Ret;
}

std::map<std::string, Record *, std::less<>> getDefs(llvm::RecordKeeper &Self) {
  std::map<std::string, Record *, std::less<>> Ret;
  for (const auto &KV : Self.getDefs())
    Ret[KV.first] = KV.second.get();
  return Ret;
}

std::vector<Record *> getAllDerivedDefinitions(RecordKeeper &Self, py::args Args) {
  auto ClassNames = Args.cast<std::vector<std::string>>();
  return getAllDerivedDefinitions(Self, ClassNames);
}

std::vector<Record *> getAllDerivedDefinitions(RecordKeeper &Self,
                                               std::string ClassName) {
  return Self.getAllDerivedDefinitions(ClassName);
}

std::vector<Record *>
getAllDerivedDefinitions(RecordKeeper &Self,
                         std::vector<std::string> &ClassNames) {
  auto CastVec = std::vector<StringRef>(ClassNames.begin(), ClassNames.end());
  return Self.getAllDerivedDefinitions(
      ArrayRef<StringRef>(CastVec.data(), CastVec.size()));
}

Record *constructRecord(RecordKeeper &Self, Record &Proto, py::dict ArgMap) {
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
    return ArgMap[Key].cast<Init *>();
  };

  uint64_t Id = ConstructedRecordId.fetch_add(1, std::memory_order_relaxed);
  std::string RecordName = "__binding_construct_" + std::to_string(Id);
  auto NewRecord = std::make_unique<Record>(RecordName, Proto.getLoc(), Self);
  Record *Constructed = NewRecord.get();

  for (const auto &SuperClass : Proto.getSuperClasses())
    Constructed->addSuperClass(SuperClass.first, SuperClass.second);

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

  Self.addDef(std::move(NewRecord));
  return Self.getDef(RecordName);
}

} // namespace

template<>
void Component<py::class_<llvm::RecordKeeper>>::define(py::class_<llvm::RecordKeeper> &Cls) {
    Cls.def(py::init<>())
      .def("getInputFilename", [](llvm::RecordKeeper &Self) {
            return Self.getInputFilename();
        }, py::return_value_policy::reference)
      .def("getClasses", &getClasses, py::return_value_policy::reference)
      .def("getClass", [](llvm::RecordKeeper &Self, std::string Name) {
            return Self.getClass(Name);
        }, py::return_value_policy::reference, py::arg("Name"))
      .def("getDefs", &getDefs, py::return_value_policy::reference)
      .def("getDef", [](llvm::RecordKeeper &Self, std::string Name){
            return Self.getDef(Name);
        }, py::return_value_policy::reference, py::arg("Name"))
      .def("getAllDerivedDefinitions",
        py::overload_cast<llvm::RecordKeeper&, std::string> (&getAllDerivedDefinitions),
        py::return_value_policy::reference, py::arg("ClassName"))
      .def("getAllDerivedDefinitions",
        py::overload_cast<llvm::RecordKeeper&, std::vector<std::string>&> (&getAllDerivedDefinitions),
        py::return_value_policy::reference, py::arg("ClassNames"))
      .def("getAllDerivedDefinitions",
        py::overload_cast<llvm::RecordKeeper&, py::args> (&getAllDerivedDefinitions), 
        py::return_value_policy::reference)
      .def("ConstructRecord", &constructRecord, py::arg("Proto"),
           py::arg("TemplateArgs"), py::return_value_policy::reference)
    ;
}
