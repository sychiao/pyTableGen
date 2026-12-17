#include "Containers.h"
#include <llvm/ADT/StringExtras.h>
#include <llvm/Support/MemoryBuffer.h>
#include <llvm/TableGen/Parser.h>
#include <pybind11/stl.h>
#include <set>
extern std::string getLLVMSourceRoot();
namespace tg {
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
  py::bind_vector<RecordVector>(M, "RecordVector");
  py::bind_vector<RecordValVector>(M, "RecordValVector");
  py::bind_vector<SMLocVector>(M, "SMLocVector");
  py::bind_map<RecordMap>(M, "RecordMap");
  py::bind_vector<InitVector>(M, "InitVector");
  py::bind_vector<StringInitVector>(M, "StringInitVector");
  py::bind_vector<SuperClassVector>(M, "SuperClassVector");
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
