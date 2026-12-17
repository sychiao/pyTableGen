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
