#include "Containers.h"
#include "Expander.h"
#include <llvm/Support/SaveAndRestore.h>
#include <set>

namespace tg {
struct Expander {};
namespace {
int64_t integer(const DagInit *D, unsigned I) {
  auto *N = dyn_cast<IntInit>(D->getArg(I));
  if (!N)
    throw py::type_error("Expected an integer set argument");
  return N->getValue();
}

// LLVM passes the format to printf and terminates on a missing def. Accept
// a single decimal substitution and check every name before evaluation.
void validateSequence(const DagInit *D, const RecordKeeper &RK) {
  auto Count = D->getNumArgs();
  if (Count != 3 && Count != 4)
    throw py::value_error("sequence needs 3 or 4 arguments");
  auto *Fmt = dyn_cast<StringInit>(D->getArg(0));
  if (!Fmt)
    throw py::type_error("Expected a sequence format");
  auto S = Fmt->getValue();
  auto Pos = S.find('%');
  if (Pos == StringRef::npos || Pos + 1 >= S.size() ||
      (S[Pos + 1] != 'u' && S[Pos + 1] != 'd') ||
      S.drop_front(Pos + 2).contains('%') || S.contains('\0'))
    throw py::value_error("sequence requires one %u or %d placeholder");
  auto From = integer(D, 1), To = integer(D, 2),
       Step = Count == 4 ? integer(D, 3) : 1;
  if (From < 0 || To < 0 || From >= (1 << 30) || To >= (1 << 30) || Step <= 0 ||
      Step > INT32_MAX)
    throw py::value_error("Invalid sequence limits or step");
  if (From > To)
    Step = -Step;
  for (auto I = From; Step > 0 ? I <= To : I >= To; I += Step) {
    auto Name = S.take_front(Pos).str() + std::to_string(I) +
                S.drop_front(Pos + 2).str();
    if (!RK.getDef(Name))
      throw py::key_error(Name);
  }
}
} // namespace
struct Theory {
  Theory() = default;
  Theory(const Theory &) = delete;
  Owner Ctx;
  std::unique_ptr<Set> ST;
  std::map<std::string, std::string> Fields;
  std::set<std::string> Expanders, Operators;
  std::exception_ptr Error;
  bool Expanding = false;

  void checkRegistration() const {
    if (Expanding)
      throw py::value_error("Cannot replace an expander during expansion");
  }
  void checkContext(Owner C) {
    if (Ctx && Ctx != C)
      throw py::value_error("SetTheory cannot mix RecordKeepers");
    Ctx = C;
  }
  // Validate recursively before entering fatal-error paths in LLVM.
  void validate(const Init *I) const {
    if (isa<DefInit>(I))
      return;
    if (auto *L = dyn_cast<ListInit>(I)) {
      for (unsigned J = 0; J < L->size(); ++J)
        validate(L->getElement(J));
      return;
    }
    auto *D = dyn_cast<DagInit>(I);
    auto *Op = D ? dyn_cast<DefInit>(D->getOperator()) : nullptr;
    if (!Op)
      throw py::type_error("Expected a def, list or set DAG");
    auto Name = Op->getDef()->getName();
    if (Operators.count(Name.str()))
      return;
    unsigned N = D->getNumArgs();
    if (Name == "sequence")
      return validateSequence(D, Ctx->Records);
    if (Name == "rotl" || Name == "rotr" || Name == "shl" || Name == "trunc" ||
        Name == "decimate") {
      if (N != 2)
        throw py::value_error("Expected a set and an integer");
      auto Amount = integer(D, 1);
      if (Amount > INT32_MAX || Amount < INT32_MIN ||
          (Name == "decimate" && Amount <= 0) ||
          (Name != "rotl" && Name != "rotr" && Amount < 0))
        throw py::value_error("Invalid set offset");
      return validate(D->getArg(0));
    }
    if (Name != "add" && Name != "sub" && Name != "and" && Name != "interleave")
      throw py::value_error("Unknown set operator: " + Name.str());
    if ((Name == "sub" && N < 2) || (Name == "and" && N != 2))
      throw py::value_error("Invalid set arity");
    for (auto *Arg : D->getArgs())
      validate(Arg);
  }

  void invoke(const std::string &Key, py::object Input, Set::RecSet &Out) {
    auto Self = py::cast(this, py::return_value_policy::reference);
    auto Result = Self.attr(Key.c_str())(Self, Input);
    if (Result.is_none())
      return;
    for (auto Item : Result) {
      if (!py::isinstance<RecordView>(Item))
        throw py::type_error("Expected a Record result");
      auto V = Item.cast<RecordView>();
      checkContext(V.Ctx);
      Out.insert(const_cast<Member>(V.Ptr));
    }
  }
  // Do not unwind Python exceptions through an LLVM built without EH.
  template <class Fn> void callback(Fn F) noexcept {
    if (Error)
      return;
    try {
      F();
    } catch (...) {
      Error = std::current_exception();
    }
  }
  void prepare() {
    if (ST)
      return;
    ST = std::make_unique<Set>();
    for (auto &Name : Expanders)
      install(*ST, Name,
              [this, Key = "_expander_" + Name](Member R, Set::RecSet &Out) {
                callback(
                    [&] { invoke(Key, py::cast(RecordView(Ctx, R)), Out); });
              });
    for (auto &Name : Operators)
      installOperator(*ST, Name,
                      [this, Key = "_operator_" + Name](const DagInit *D,
                                                        Set::RecSet &Out) {
                        callback([&] { invoke(Key, wrap(Ctx, D), Out); });
                      });
    for (auto &[Name, FieldName] : Fields)
      install(*ST, Name,
              [this, FieldName = FieldName](Member R, Set::RecSet &Out) {
                callback([&] {
                  auto *F = R->getValue(FieldName);
                  if (!F || !F->getValue())
                    throw py::key_error(FieldName);
                  evaluateInto(F->getValue(), Out);
                });
              });
  }
  void finish(bool Nested) {
    if (!Error)
      return;
    auto E = Error;
    if (!Nested) {
      // LLVM memoizes partial expansions before invoking the callback.
      ST.reset();
      Error = nullptr;
    }
    std::rethrow_exception(E);
  }
  RecordVector records(ArrayRef<Member> Items) const {
    RecordVector Out;
    for (auto *Item : Items)
      Out.emplace_back(Ctx, Item);
    return Out;
  }
  py::object expand(const RecordView &R) {
    checkContext(R.Ctx);
    prepare();
    llvm::SaveAndRestore<bool> Guard(Expanding, true);
    auto *Result = ST->expand(const_cast<Member>(R.Ptr));
    finish(Guard.get());
    return Result ? py::cast(records(*Result)) : py::none();
  }
  void evaluateInto(const Init *I, Set::RecSet &Out) {
    validate(I);
    ST->evaluate(const_cast<Init *>(I), Out, {});
  }
  RecordVector evaluate(py::object Input) {
    std::vector<View<Init>> Items;
    if (py::isinstance<View<Init>>(Input))
      Items.push_back(Input.cast<View<Init>>());
    else
      for (auto Item : Input) {
        if (!py::isinstance<View<Init>>(Item))
          throw py::type_error("Expected an Init");
        Items.push_back(Item.cast<View<Init>>());
      }
    for (auto &Item : Items)
      checkContext(Item.Ctx);
    prepare();
    llvm::SaveAndRestore<bool> Guard(Expanding, true);
    Set::RecSet Out;
    for (auto &Item : Items) {
      evaluateInto(Item.Ptr, Out);
      finish(Guard.get());
    }
    return records(Out.takeVector());
  }
  void field(std::string Name, std::string MemberName) {
    checkRegistration();
    Fields[Name] = MemberName;
    Expanders.erase(Name);
    ST.reset();
  }
  void addOperator(std::string Name, py::object Fn) {
    checkRegistration();
    if (!PyCallable_Check(Fn.ptr()))
      throw py::type_error("Expected an operator callback");
    auto Self = py::cast(this, py::return_value_policy::reference);
    Self.attr(("_operator_" + Name).c_str()) = Fn;
    Operators.insert(Name);
    ST.reset();
  }
  void add(py::object Obj, py::args Args, py::kwargs Kw) {
    checkRegistration();
    if (py::isinstance<py::str>(Obj))
      throw std::runtime_error("Expected expander");
    auto Name = py::str(py::hasattr(Obj, "__name__")
                            ? Obj.attr("__name__")
                            : Obj.attr("__class__").attr("__name__"));
    if (PyType_Check(Obj.ptr()))
      Obj = Obj(*Args, **Kw);
    else if (Args.size() || Kw.size())
      throw std::runtime_error(
          "Constructor arguments require an expander class");
    if (py::hasattr(Obj, "expand"))
      Obj = Obj.attr("expand");
    if (!PyCallable_Check(Obj.ptr()))
      throw std::runtime_error("Expected a callable");
    // Keep the Python callback in a GC-visible dictionary. A closure may
    // retain the SetTheory object itself.
    auto Self = py::cast(this, py::return_value_policy::reference);
    auto Key = "_expander_" + Name.cast<std::string>();
    Self.attr(Key.c_str()) = Obj;
    Fields.erase(Name.cast<std::string>());
    Expanders.insert(Name.cast<std::string>());
    ST.reset();
  }
};
void bindSets(py::module_ &M) {
  py::class_<Expander>(M, "Expander")
      .def(py::init<>())
      .def("expand", [](Expander &, Theory &, RecordView) {
        throw py::type_error("Override expand");
      });
  py::class_<Theory>(M, "SetTheory", py::dynamic_attr())
      .def(py::init<>())
      .def("expand", &Theory::expand)
      .def("addExpander", &Theory::add)
      .def("evaluate", &Theory::evaluate)
      .def("addOperator", &Theory::addOperator)
      .def("addFieldExpander", &Theory::field);
}
} // namespace tg
