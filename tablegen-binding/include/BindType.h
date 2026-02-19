#include <pybind11/pybind11.h>
#include <pybind11/stl_bind.h>
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/ToolOutputFile.h"
#include "llvm/TableGen/Error.h"
#include "llvm/TableGen/Main.h"
#include "llvm/TableGen/Record.h"

namespace py = pybind11;
using namespace llvm;

typedef std::vector<std::string> StringVector;
typedef std::vector<llvm::Record *> RecordVector;
typedef std::vector<llvm::RecordVal> RecordValVector;
typedef std::vector<llvm::Init *> InitVector;
typedef std::vector<llvm::StringInit *> StringInitVector;
typedef std::map<std::string, llvm::Record *, std::less<>> RecordMap;
typedef std::vector<llvm::SMLoc> SMLocVector;
typedef std::vector<std::pair<llvm::Record *, llvm::SMRange>> SuperClassVector;

PYBIND11_MAKE_OPAQUE(RecordVector)
PYBIND11_MAKE_OPAQUE(RecordValVector)
PYBIND11_MAKE_OPAQUE(StringVector)
PYBIND11_MAKE_OPAQUE(RecordMap)
PYBIND11_MAKE_OPAQUE(SMLocVector)
PYBIND11_MAKE_OPAQUE(InitVector)
PYBIND11_MAKE_OPAQUE(StringInitVector)
PYBIND11_MAKE_OPAQUE(SuperClassVector)


