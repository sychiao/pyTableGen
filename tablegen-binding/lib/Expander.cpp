#include "Expander.h"
namespace tg {
// This translation unit has no pybind11 dependency and needs no RTTI.
class Adapter final : public Set::Expander {
  Callback Fn;
  void anchor() override {}

public:
  explicit Adapter(Callback F) : Fn(std::move(F)) {}
  void expand(Set &, Member R, Set::RecSet &Out) override { Fn(R, Out); }
};
void install(Set &S, llvm::StringRef Name, Callback Fn) {
  S.addExpander(Name, std::make_unique<Adapter>(std::move(Fn)));
}
} // namespace tg

namespace tg {
class OperatorAdapter final : public Set::Operator {
  OperatorCallback Fn;
  void anchor() override {}

public:
  explicit OperatorAdapter(OperatorCallback F) : Fn(std::move(F)) {}
  using Dag = std::conditional_t<std::is_const_v<std::remove_pointer_t<Member>>,
                                 const llvm::DagInit, llvm::DagInit>;
  void apply(Set &, Dag *Expr, Set::RecSet &Out,
             llvm::ArrayRef<llvm::SMLoc>) override {
    Fn(Expr, Out);
  }
};
void installOperator(Set &S, llvm::StringRef Name, OperatorCallback Fn) {
  S.addOperator(Name, std::make_unique<OperatorAdapter>(std::move(Fn)));
}
} // namespace tg
