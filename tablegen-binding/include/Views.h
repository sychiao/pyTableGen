#pragma once
#include <llvm/Config/llvm-config.h>
#include <llvm/Support/SourceMgr.h>
#include <llvm/TableGen/Record.h>
#include <map>
#include <memory>
#include <pybind11/pybind11.h>
#include <vector>

namespace py = pybind11;
namespace tg {
using namespace llvm;
struct Construction {
  const Record *Prototype;
  std::vector<std::pair<std::string, const Init *>> Arguments;
};
struct Context {
  std::map<const Record *, Construction> Constructions;
  unsigned MacroLines = 0;
  SourceMgr Sources;
  RecordKeeper Records;
  // Initializers interned in Records may retain pointers to a template
  // instance. Keep instances in the same arena, outside the public def map.
  std::vector<std::unique_ptr<Record>> Instances;
};
using Owner = std::shared_ptr<Context>;

// Never ask pybind11 to dynamic_cast an LLVM object. Only these local
// view types participate in Python inheritance.
template <class T> struct Handle {
  Owner Ctx;
  const T *Ptr;
  Handle(Owner C, const T *P) : Ctx(std::move(C)), Ptr(P) {}
};
template <class T>
using Base = std::conditional_t<
    std::is_base_of_v<RecTy, T> && !std::is_same_v<T, RecTy>, RecTy,
    std::conditional_t<
        std::is_base_of_v<OpInit, T> && !std::is_same_v<T, OpInit>, OpInit,
        std::conditional_t<std::is_base_of_v<TypedInit, T> &&
                               !std::is_same_v<T, TypedInit>,
                           TypedInit,
                           std::conditional_t<std::is_base_of_v<Init, T> &&
                                                  !std::is_same_v<T, Init>,
                                              Init, void>>>>;
template <class T> struct View;
template <class T>
using Parent =
    std::conditional_t<std::is_void_v<Base<T>>, Handle<T>, View<Base<T>>>;
template <class T> struct View : Parent<T> {
  View(Owner C, const T *P) : Parent<T>(std::move(C), P) {}
  const T *operator->() const { return static_cast<const T *>(this->Ptr); }
};
// SMLoc and SMRange are small values containing borrowed buffer pointers.
template <class T> struct SourceHandle {
  Owner Ctx;
  T Value;
};
using Location = SourceHandle<SMLoc>;
using Range = SourceHandle<SMRange>;
using RecordView = View<Record>;
RecordView instantiate(RecordView, py::args, py::kwargs);
using Field = View<RecordVal>;
py::object wrap(Owner, const Init *);
py::object wrap(Owner, const RecTy *);
inline py::object wrap(Owner C, const Record *R) {
  return R ? py::cast(RecordView(C, R)) : py::none();
}
template <class T, class... Derived> py::object dispatch(Owner C, const T *P) {
  if (!P)
    return py::none();
  py::object Result;
  if (!((isa<Derived>(P) &&
         (Result = py::cast(View<Derived>(C, cast<Derived>(P))), true)) ||
        ...))
    return py::cast(View<T>(C, P));
  return Result;
}
void bindRecords(py::module_ &);
void bindKeeper(py::module_ &);
void bindInit(py::module_ &);
void bindTypes(py::module_ &);
void bindSets(py::module_ &);
} // namespace tg
