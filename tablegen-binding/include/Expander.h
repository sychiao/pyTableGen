#pragma once
#include <functional>
#include <llvm/TableGen/SetTheory.h>
namespace tg {
using Set = llvm::SetTheory;
using Member = Set::RecVec::value_type;
using Callback = std::function<void(Member, Set::RecSet &)>;
void install(Set &, llvm::StringRef, Callback);
} // namespace tg
