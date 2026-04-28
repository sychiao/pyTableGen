#pragma once

#include <pybind11/pybind11.h>
#include "BindType.h"
#include "BindSetTheory.h"
#include <memory>
#include <utility>
#include <vector>

namespace py = pybind11;

template <typename ComponentT>
struct Component {
  static void define(ComponentT &) {}
};

class BindingComponent {
public:
  virtual ~BindingComponent() = default;
  virtual void define() = 0;
};

template <typename ComponentT>
class TypedBindingComponent final : public BindingComponent {
public:
  template <typename... CtorArgs>
  TypedBindingComponent(py::module_ &M, const char *Name, CtorArgs &&...Args)
      : BoundClass(M, Name, std::forward<CtorArgs>(Args)...) {}

  void define() override { Component<ComponentT>::define(BoundClass); }

  ComponentT &get() { return BoundClass; }

private:
  ComponentT BoundClass;
};

class BindingRegistry {
public:
  explicit BindingRegistry(py::module_ &M) : Mod(M) {}

  template <typename ComponentT, typename... CtorArgs>
  ComponentT &declare_component(const char *Name, CtorArgs &&...Args) {
    auto C = std::make_unique<TypedBindingComponent<ComponentT>>(
        Mod, Name, std::forward<CtorArgs>(Args)...);
    ComponentT &Ref = C->get();
    Components.push_back(std::move(C));
    return Ref;
  }

  void define_methods() {
    for (auto &C : Components)
      C->define();
  }

private:
  py::module_ &Mod;
  std::vector<std::unique_ptr<BindingComponent>> Components;
};

// Forward-declare every Component<> specialization that lib/*.cpp provides
// so main_module.cpp instantiates the right define() (not the empty primary
// template). Without these declarations, explicit specializations defined in
// other translation units are not visible at the point of instantiation, and
// TypedBindingComponent<X>::define() ends up calling the no-op base.

template <>
void Component<py::class_<llvm::RecordKeeper>>::define(
    py::class_<llvm::RecordKeeper> &);
template <>
void Component<py::class_<llvm::Record>>::define(py::class_<llvm::Record> &);
template <>
void Component<py::class_<llvm::RecordVal>>::define(
    py::class_<llvm::RecordVal> &);
template <>
void Component<py::class_<llvm::SMLoc>>::define(py::class_<llvm::SMLoc> &);
template <>
void Component<py::class_<llvm::SMRange>>::define(py::class_<llvm::SMRange> &);

template <>
void Component<py::enum_<llvm::RecTy::RecTyKind>>::define(
    py::enum_<llvm::RecTy::RecTyKind> &);
template <>
void Component<py::class_<llvm::RecTy>>::define(py::class_<llvm::RecTy> &);
template <>
void Component<py::class_<llvm::BitRecTy, llvm::RecTy>>::define(
    py::class_<llvm::BitRecTy, llvm::RecTy> &);
template <>
void Component<py::class_<llvm::BitsRecTy, llvm::RecTy>>::define(
    py::class_<llvm::BitsRecTy, llvm::RecTy> &);
template <>
void Component<py::class_<llvm::DagRecTy, llvm::RecTy>>::define(
    py::class_<llvm::DagRecTy, llvm::RecTy> &);
template <>
void Component<py::class_<llvm::IntRecTy, llvm::RecTy>>::define(
    py::class_<llvm::IntRecTy, llvm::RecTy> &);
template <>
void Component<py::class_<llvm::ListRecTy, llvm::RecTy>>::define(
    py::class_<llvm::ListRecTy, llvm::RecTy> &);
template <>
void Component<py::class_<llvm::RecordRecTy, llvm::RecTy>>::define(
    py::class_<llvm::RecordRecTy, llvm::RecTy> &);
template <>
void Component<py::class_<llvm::StringRecTy, llvm::RecTy>>::define(
    py::class_<llvm::StringRecTy, llvm::RecTy> &);

template <>
void Component<py::enum_<BindInit::InitKind>>::define(
    py::enum_<BindInit::InitKind> &);
template <>
void Component<py::enum_<BindBinOpInit::BinaryOp>>::define(
    py::enum_<BindBinOpInit::BinaryOp> &);
template <>
void Component<py::enum_<BindUnOpInit::UnaryOp>>::define(
    py::enum_<BindUnOpInit::UnaryOp> &);
template <>
void Component<py::enum_<llvm::StringInit::StringFormat>>::define(
    py::enum_<llvm::StringInit::StringFormat> &);

template <>
void Component<py::class_<llvm::Init>>::define(py::class_<llvm::Init> &);
template <>
void Component<py::class_<llvm::TypedInit, llvm::Init>>::define(
    py::class_<llvm::TypedInit, llvm::Init> &);
template <>
void Component<py::class_<llvm::UnsetInit, llvm::Init>>::define(
    py::class_<llvm::UnsetInit, llvm::Init> &);
template <>
void Component<py::class_<llvm::BitInit, llvm::TypedInit>>::define(
    py::class_<llvm::BitInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::BitsInit, llvm::TypedInit>>::define(
    py::class_<llvm::BitsInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::IntInit, llvm::TypedInit>>::define(
    py::class_<llvm::IntInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::StringInit, llvm::TypedInit>>::define(
    py::class_<llvm::StringInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::ListInit, llvm::TypedInit>>::define(
    py::class_<llvm::ListInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::DagInit, llvm::TypedInit>>::define(
    py::class_<llvm::DagInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::OpInit, llvm::TypedInit>>::define(
    py::class_<llvm::OpInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::BinOpInit, llvm::OpInit>>::define(
    py::class_<llvm::BinOpInit, llvm::OpInit> &);
template <>
void Component<py::class_<llvm::UnOpInit, llvm::OpInit>>::define(
    py::class_<llvm::UnOpInit, llvm::OpInit> &);
template <>
void Component<py::class_<llvm::TernOpInit, llvm::OpInit>>::define(
    py::class_<llvm::TernOpInit, llvm::OpInit> &);
template <>
void Component<py::class_<llvm::DefInit, llvm::TypedInit>>::define(
    py::class_<llvm::DefInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::VarInit, llvm::TypedInit>>::define(
    py::class_<llvm::VarInit, llvm::TypedInit> &);
template <>
void Component<py::class_<llvm::VarBitInit, llvm::TypedInit>>::define(
    py::class_<llvm::VarBitInit, llvm::TypedInit> &);

template <> void Component<PySetTheoryClass>::define(PySetTheoryClass &);
template <> void Component<PyExpanderClass>::define(PyExpanderClass &);
