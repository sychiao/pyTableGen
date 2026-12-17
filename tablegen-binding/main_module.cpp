#include "Containers.h"
#include <llvm/ADT/StringExtras.h>
#include <llvm/Support/MemoryBuffer.h>
#include <llvm/TableGen/Parser.h>
#include <pybind11/stl.h>
#include <set>
extern std::string getLLVMSourceRoot();
namespace tg {
// Returning references into growable STL containers would let Python
// invalidate an escaped element. Copy the small handles on every lookup.
template <class V> static void snapshot(py::module_ &M, const char *Name) {
  py::class_<V>(M, Name)
      .def("__len__", [](const V &Items) { return Items.size(); })
      .def("__getitem__",
           [](const V &Items, py::ssize_t I) {
             if (I < 0)
               I += static_cast<py::ssize_t>(Items.size());
             if (I < 0 || static_cast<size_t>(I) >= Items.size())
               throw py::index_error();
             return Items[I];
           })
      .def("__getitem__",
           [](const V &Items, py::slice Slice) {
             size_t Start, Stop, Step, Count;
             if (!Slice.compute(Items.size(), &Start, &Stop, &Step, &Count))
               throw py::error_already_set();
             V Result;
             for (size_t I = 0; I < Count; ++I, Start += Step)
               Result.push_back(Items[Start]);
             return Result;
           })
      .def(
          "__iter__",
          [](const V &Items) {
            return py::make_iterator<py::return_value_policy::copy>(
                Items.begin(), Items.end());
          },
          py::keep_alive<0, 1>());
}
static Owner parse(std::string File, py::iterable Includes,
                   py::iterable Macros) {
  auto Input = MemoryBuffer::getFile(File);
  if (!Input)
    return {};
  auto C = std::make_shared<Context>();
  StringVector Dirs;
  for (auto Dir : Includes)
    Dirs.push_back(py::cast<std::string>(Dir));
  C->Sources.setIncludeDirs(Dirs);
  // The public parser has no command-line macro parameter. Use TableGen's
  // own preprocessor, rejecting arbitrary source text in macro names.
  std::set<std::string> Names;
  std::string Prefix;
  for (auto Item : Macros) {
    auto Name = py::cast<std::string>(Item);
    if (Name.empty() || isDigit(Name.front()) ||
        !llvm::all_of(Name, [](char X) { return isAlnum(X) || X == '_'; }))
      throw py::value_error("Invalid macro name");
    if (Names.insert(Name).second)
      Prefix += "#define " + Name + "\n";
  }
  if (!Prefix.empty())
    *Input = MemoryBuffer::getMemBufferCopy(
        Prefix + (*Input)->getBuffer().str(), File);
  C->Sources.AddNewSourceBuffer(std::move(*Input), SMLoc());
  if (TableGenParseFile(C->Sources, C->Records))
    return {};
  return C;
}
} // namespace tg
PYBIND11_MODULE(binding, M) {
  using namespace tg;
  py::bind_vector<StringVector>(M, "StringVector");
  snapshot<RecordVector>(M, "RecordVector");
  snapshot<RecordValVector>(M, "RecordValVector");
  snapshot<SMLocVector>(M, "SMLocVector");
  py::class_<RecordMap>(M, "RecordMap")
      .def("__len__", &RecordMap::size)
      .def("__contains__",
           [](const RecordMap &Items, std::string Name) {
             return Items.count(Name) != 0;
           })
      .def("__getitem__",
           [](const RecordMap &Items, std::string Name) {
             auto It = Items.find(Name);
             if (It == Items.end())
               throw py::key_error(Name);
             return It->second;
           })
      .def(
          "__iter__",
          [](const RecordMap &Items) {
            return py::make_key_iterator(Items.begin(), Items.end());
          },
          py::keep_alive<0, 1>())
      .def("keys",
           [](const RecordMap &Items) {
             py::list Out;
             for (auto &KV : Items)
               Out.append(KV.first);
             return Out;
           })
      .def("values",
           [](const RecordMap &Items) {
             py::list Out;
             for (auto &KV : Items)
               Out.append(py::cast(KV.second, py::return_value_policy::copy));
             return Out;
           })
      .def("items", [](const RecordMap &Items) {
        py::list Out;
        for (auto &KV : Items)
          Out.append(py::make_tuple(KV.first, RecordView(KV.second)));
        return Out;
      });
  snapshot<InitVector>(M, "InitVector");
  snapshot<StringInitVector>(M, "StringInitVector");
  snapshot<SuperClassVector>(M, "SuperClassVector");
  bindKeeper(M);
  bindRecords(M);
  bindTypes(M);
  bindInit(M);
  bindSets(M);
  M.def("getLLVMSourceLoc", &getLLVMSourceRoot);
  M.def("ParseTableGen",
        [](std::string F) { return parse(F, py::tuple(), py::tuple()); });
  M.def("ParseTableGen",
        [](std::string F, py::iterable I) { return parse(F, I, py::tuple()); });
  M.def("ParseTableGen", &parse);
}
