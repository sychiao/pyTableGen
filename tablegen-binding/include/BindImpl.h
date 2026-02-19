#pragma once

#include <pybind11/pybind11.h>
#include "BindType.h"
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
