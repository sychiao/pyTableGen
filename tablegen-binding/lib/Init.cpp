#include "Containers.h"
#include <pybind11/stl.h>
namespace tg {
py::object wrap(Owner C, const Init *P) {
  return dispatch<Init, BitInit, BitsInit, IntInit, StringInit, DefInit,
                  ListInit, DagInit, VarBitInit, VarInit, BinOpInit, UnOpInit,
                  TernOpInit, UnsetInit, ArgumentInit, AnonymousNameInit,
                  CondOpInit, FieldInit, VarDefInit, FoldOpInit, IsAOpInit,
                  ExistsOpInit,
#if LLVM_VERSION_MAJOR >= 21
                  InstancesOpInit,
#endif
                  TypedInit>(C, P);
}
void bindInit(py::module_ &M) {
  using Kind = decltype(std::declval<Init>().getKind());
  py::enum_<Kind>(M, "InitKind")
      .value("IK_ArgumentInit", Kind::IK_ArgumentInit)
#if LLVM_VERSION_MAJOR >= 21
      .value("IK_InstancesOpInit", Kind::IK_InstancesOpInit)
#endif
      .value("IK_First", Kind::IK_First)
      .value("IK_FirstTypedInit", Kind::IK_FirstTypedInit)
      .value("IK_BitInit", Kind::IK_BitInit)
      .value("IK_BitsInit", Kind::IK_BitsInit)
      .value("IK_DagInit", Kind::IK_DagInit)
      .value("IK_DefInit", Kind::IK_DefInit)
      .value("IK_FieldInit", Kind::IK_FieldInit)
      .value("IK_IntInit", Kind::IK_IntInit)
      .value("IK_ListInit", Kind::IK_ListInit)
      .value("IK_FirstOpInit", Kind::IK_FirstOpInit)
      .value("IK_BinOpInit", Kind::IK_BinOpInit)
      .value("IK_TernOpInit", Kind::IK_TernOpInit)
      .value("IK_UnOpInit", Kind::IK_UnOpInit)
      .value("IK_LastOpInit", Kind::IK_LastOpInit)
      .value("IK_CondOpInit", Kind::IK_CondOpInit)
      .value("IK_FoldOpInit", Kind::IK_FoldOpInit)
      .value("IK_IsAOpInit", Kind::IK_IsAOpInit)
      .value("IK_ExistsOpInit", Kind::IK_ExistsOpInit)
      .value("IK_AnonymousNameInit", Kind::IK_AnonymousNameInit)
      .value("IK_StringInit", Kind::IK_StringInit)
      .value("IK_VarInit", Kind::IK_VarInit)
      .value("IK_VarBitInit", Kind::IK_VarBitInit)
      .value("IK_VarDefInit", Kind::IK_VarDefInit)
      .value("IK_LastTypedInit", Kind::IK_LastTypedInit)
      .value("IK_UnsetInit", Kind::IK_UnsetInit);
  py::enum_<UnOpInit::UnaryOp>(M, "UnaryOp")
      .value("TOLOWER", UnOpInit::TOLOWER)
      .value("TOUPPER", UnOpInit::TOUPPER)
      .value("LOG2", UnOpInit::LOG2)
#if LLVM_VERSION_MAJOR >= 21
      .value("REPR", UnOpInit::REPR)
      .value("LISTFLATTEN", UnOpInit::LISTFLATTEN)
      .value("INITIALIZED", UnOpInit::INITIALIZED)
#endif
      .value("CAST", UnOpInit::CAST)
      .value("NOT", UnOpInit::NOT)
      .value("HEAD", UnOpInit::HEAD)
      .value("TAIL", UnOpInit::TAIL)
      .value("SIZE", UnOpInit::SIZE)
      .value("EMPTY", UnOpInit::EMPTY)
      .value("GETDAGOP", UnOpInit::GETDAGOP);
  py::enum_<BinOpInit::BinaryOp>(M, "BinaryOp")
      .value("DIV", BinOpInit::DIV)
      .value("LISTSPLAT", BinOpInit::LISTSPLAT)
      .value("LISTREMOVE", BinOpInit::LISTREMOVE)
      .value("LISTELEM", BinOpInit::LISTELEM)
      .value("LISTSLICE", BinOpInit::LISTSLICE)
      .value("RANGEC", BinOpInit::RANGEC)
      .value("INTERLEAVE", BinOpInit::INTERLEAVE)
      .value("CONCAT", BinOpInit::CONCAT)
      .value("GETDAGARG", BinOpInit::GETDAGARG)
      .value("GETDAGNAME", BinOpInit::GETDAGNAME)
      .value("SETDAGOP", BinOpInit::SETDAGOP)
#if LLVM_VERSION_MAJOR >= 21
      .value("MATCH", BinOpInit::MATCH)
#else
      .value("RANGE", BinOpInit::RANGE)
#endif
      .value("ADD", BinOpInit::ADD)
      .value("SUB", BinOpInit::SUB)
      .value("MUL", BinOpInit::MUL)
      .value("OR", BinOpInit::OR)
      .value("AND", BinOpInit::AND)
      .value("XOR", BinOpInit::XOR)
      .value("SHL", BinOpInit::SHL)
      .value("SRA", BinOpInit::SRA)
      .value("SRL", BinOpInit::SRL)
      .value("LISTCONCAT", BinOpInit::LISTCONCAT)
      .value("STRCONCAT", BinOpInit::STRCONCAT)
      .value("EQ", BinOpInit::EQ)
      .value("NE", BinOpInit::NE)
      .value("LT", BinOpInit::LT)
      .value("LE", BinOpInit::LE)
      .value("GT", BinOpInit::GT)
      .value("GE", BinOpInit::GE);
  py::enum_<TernOpInit::TernaryOp>(M, "TernaryOp")
      .value("SUBST", TernOpInit::SUBST)
      .value("FOREACH", TernOpInit::FOREACH)
      .value("FILTER", TernOpInit::FILTER)
      .value("IF", TernOpInit::IF)
      .value("DAG", TernOpInit::DAG)
      .value("SUBSTR", TernOpInit::SUBSTR)
      .value("FIND", TernOpInit::FIND)
      .value("SETDAGARG", TernOpInit::SETDAGARG)
      .value("SETDAGNAME", TernOpInit::SETDAGNAME)
#if LLVM_VERSION_MAJOR >= 21
      .value("RANGE", TernOpInit::RANGE)
#endif
      ;
  py::enum_<StringInit::StringFormat>(M, "StringFormat")
      .value("SF_String", StringInit::StringFormat::SF_String)
      .value("SF_Code", StringInit::StringFormat::SF_Code);
  py::class_<View<Init>>(M, "Init")
      .def("getRecordKeeper", [](View<Init> V) { return V.Ctx; })
      .def("getAsUnquotedString",
           [](View<Init> V) { return V->getAsUnquotedString(); })
      .def("isComplete", [](View<Init> V) { return V->isComplete(); })
      .def("getFieldType",
           [](View<Init> V, std::string N) {
             return wrap(V.Ctx,
                         V->getFieldType(StringInit::get(V.Ctx->Records, N)));
           })
      .def("getAsString", [](View<Init> V) { return V->getAsString(); })
      .def("isConcrete", [](View<Init> V) { return V->isConcrete(); })
      .def("getKind", [](View<Init> V) { return V->getKind(); })
      .def("getBit", [](View<Init> V, unsigned I) {
        if (auto *Bits = dyn_cast<BitsInit>(V.Ptr)) {
          if (I >= Bits->getNumBits())
            throw py::index_error();
        } else if (isa<IntInit>(V.Ptr)) {
          if (I >= 64)
            throw py::index_error();
        } else if (isa<BitInit>(V.Ptr)) {
          if (I)
            throw py::index_error();
        } else if (!isa<UnsetInit>(V.Ptr))
          throw py::type_error("Expected bit, bits or int");
        return wrap(V.Ctx, V->getBit(I));
      });
  py::class_<View<TypedInit>, View<Init>>(M, "TypedInit")
      .def_static("classof", [](View<Init> V) { return isa<TypedInit>(V.Ptr); })
      .def("getType",
           [](View<TypedInit> V) { return wrap(V.Ctx, V->getType()); });
  py::class_<View<UnsetInit>, View<Init>>(M, "UnsetInit");
  py::class_<View<BitInit>, View<TypedInit>>(M, "BitInit")
      .def("getValue", [](View<BitInit> V) { return V->getValue(); });
  py::class_<View<BitsInit>, View<TypedInit>>(M, "BitsInit")
      .def("getBits",
           [](View<BitsInit> V) {
             InitVector Out;
             for (unsigned I = 0; I < V->getNumBits(); ++I)
               Out.push_back(wrap(V.Ctx, V->getBit(I)));
             return Out;
           })
      .def("getNumBits", [](View<BitsInit> V) { return V->getNumBits(); })
      .def("isComplete", [](View<BitsInit> V) { return V->isComplete(); })
      .def("allInComplete",
           [](View<BitsInit> V) { return V->allInComplete(); });
  py::class_<View<IntInit>, View<TypedInit>>(M, "IntInit")
      .def_static(
          "get",
          [](Owner C, int64_t Value) {
            return wrap(C, IntInit::get(C->Records, Value));
          },
          py::arg("RK").none(false), py::arg("Value"))
      .def("getValue", [](View<IntInit> V) { return V->getValue(); });
  py::class_<View<StringInit>, View<TypedInit>>(M, "StringInit")
      .def_static("determineFormat", &StringInit::determineFormat)
      .def("hasCodeFormat",
           [](View<StringInit> V) { return V->hasCodeFormat(); })
      .def("getValue", [](View<StringInit> V) { return V->getValue().str(); })
      .def("getFormat", [](View<StringInit> V) { return V->getFormat(); })
      .def("getAsUnquotedString",
           [](View<StringInit> V) { return V->getAsUnquotedString(); });
  py::class_<View<DefInit>, View<TypedInit>>(M, "DefInit")
      .def("getDef", [](View<DefInit> V) { return wrap(V.Ctx, V->getDef()); });
  py::class_<View<VarInit>, View<TypedInit>>(M, "VarInit")
      .def("getName", [](View<VarInit> V) { return V->getName().str(); })
      .def("getNameInit",
           [](View<VarInit> V) { return wrap(V.Ctx, V->getNameInit()); })
      .def("getNameInitAsString",
           [](View<VarInit> V) { return V->getNameInitAsString(); });
  py::class_<View<VarBitInit>, View<TypedInit>>(M, "VarBitInit")
      .def("getBitVar",
           [](View<VarBitInit> V) { return wrap(V.Ctx, V->getBitVar()); })
      .def("getBitNum", [](View<VarBitInit> V) { return V->getBitNum(); });
  using List = View<ListInit>;
  py::class_<List, View<TypedInit>>(M, "ListInit")
      .def("size", [](List V) { return V->size(); })
      .def("empty", [](List V) { return V->empty(); })
      .def("isComplete", [](List V) { return V->isComplete(); })
      .def("getElementType",
           [](List V) { return wrap(V.Ctx, V->getElementType()); })
      .def("getElement",
           [](List V, unsigned I) {
             if (I >= V->size())
               throw py::index_error();
             return wrap(V.Ctx, V->getElement(I));
           })
      .def("getElementAsRecord",
           [](List V, unsigned I) {
             if (I >= V->size())
               throw py::index_error();
             auto *D = dyn_cast<DefInit>(V->getElement(I));
             if (!D)
               throw py::type_error();
             return wrap(V.Ctx, D->getDef());
           })
      .def("getValues", [](List V) {
        InitVector Out;
        for (unsigned I = 0; I < V->size(); ++I)
          Out.push_back(wrap(V.Ctx, V->getElement(I)));
        return Out;
      });
  M.attr("ListInit").attr("getElements") = M.attr("ListInit").attr("getValues");
  using Dag = View<DagInit>;
  py::class_<Dag, View<TypedInit>>(M, "DagInit")
      .def("getArgNameStr",
           [](Dag V, unsigned I) {
             if (I >= V->getArgNames().size())
               throw py::index_error();
             return V->getArgNameStr(I).str();
           })
      .def("getArgNo",
           [](Dag V, std::string Name) { return V->getArgNo(Name); })
      .def("getOperatorAsDef",
           [](Dag V) {
             auto *D = dyn_cast<DefInit>(V->getOperator());
             if (!D)
               throw py::type_error("DAG operator is not a def");
             return wrap(V.Ctx, D->getDef());
           })
      .def("arg_empty", [](Dag V) { return V->getArgs().empty(); })
      .def("name_empty", [](Dag V) { return V->getArgNames().empty(); })
      .def("arg_size", [](Dag V) { return V->getArgs().size(); })
      .def("name_size", [](Dag V) { return V->getArgNames().size(); })
      .def("getArgAndNames",
           [](Dag V) {
             py::list Out;
             for (unsigned I = 0; I < V->getNumArgs(); ++I)
               Out.append(py::make_tuple(wrap(V.Ctx, V->getArg(I)),
                                         wrap(V.Ctx, V->getArgName(I))));
             return Out;
           })
      .def("getOperator", [](Dag V) { return wrap(V.Ctx, V->getOperator()); })
      .def("getName", [](Dag V) { return wrap(V.Ctx, V->getName()); })
      .def("getNameStr", [](Dag V) { return V->getNameStr().str(); })
      .def("getNumArgs", [](Dag V) { return V->getNumArgs(); })
      .def("getArg",
           [](Dag V, unsigned I) {
             if (I >= V->getNumArgs())
               throw py::index_error();
             return wrap(V.Ctx, V->getArg(I));
           })
      .def("getArgName",
           [](Dag V, unsigned I) {
             if (I >= V->getNumArgs())
               throw py::index_error();
             return wrap(V.Ctx, V->getArgName(I));
           })
      .def("getArgs",
           [](Dag V) {
             InitVector Out;
             for (auto *P : V->getArgs())
               Out.push_back(wrap(V.Ctx, P));
             return Out;
           })
      .def("getArgNames", [](Dag V) {
        StringInitVector Out;
        for (auto *P : V->getArgNames())
          Out.push_back(wrap(V.Ctx, P));
        return Out;
      });
  py::class_<View<OpInit>, View<TypedInit>>(M, "OpInit")
      .def("getOperand",
           [](View<OpInit> V, unsigned I) {
             if (auto *U = dyn_cast<UnOpInit>(V.Ptr)) {
               if (I)
                 throw py::index_error();
               return wrap(V.Ctx, U->getOperand());
             }
             if (auto *B = dyn_cast<BinOpInit>(V.Ptr)) {
               if (I >= 2)
                 throw py::index_error();
               return wrap(V.Ctx, I ? B->getRHS() : B->getLHS());
             }
             auto *T = cast<TernOpInit>(V.Ptr);
             if (I >= 3)
               throw py::index_error();
             return wrap(V.Ctx, I == 0   ? T->getLHS()
                                : I == 1 ? T->getMHS()
                                         : T->getRHS());
           })
      .def("getNumOperands", [](View<OpInit> V) {
        return isa<UnOpInit>(V.Ptr) ? 1 : isa<BinOpInit>(V.Ptr) ? 2 : 3;
      });
  py::class_<View<BinOpInit>, View<OpInit>>(M, "BinOpInit")
      .def("getOpcode", [](View<BinOpInit> V) { return V->getOpcode(); })
      .def("getLHS", [](View<BinOpInit> V) { return wrap(V.Ctx, V->getLHS()); })
      .def("getRHS",
           [](View<BinOpInit> V) { return wrap(V.Ctx, V->getRHS()); });
  py::class_<View<UnOpInit>, View<OpInit>>(M, "UnOpInit")
      .def("getOpcode", [](View<UnOpInit> V) { return V->getOpcode(); })
      .def(
          "getOperand",
          [](View<UnOpInit> V, unsigned I) {
            if (I)
              throw py::index_error();
            return wrap(V.Ctx, V->getOperand());
          },
          py::arg("index") = 0);
  py::class_<View<TernOpInit>, View<OpInit>>(M, "TernOpInit")
      .def("getOpcode", [](View<TernOpInit> V) { return V->getOpcode(); })
      .def("getLHS",
           [](View<TernOpInit> V) { return wrap(V.Ctx, V->getLHS()); })
      .def("getMHS",
           [](View<TernOpInit> V) { return wrap(V.Ctx, V->getMHS()); })
      .def("getRHS",
           [](View<TernOpInit> V) { return wrap(V.Ctx, V->getRHS()); });

  using Arg = View<ArgumentInit>;
  py::class_<Arg, View<Init>>(M, "ArgumentInit")
      .def("isNamed", [](Arg V) { return V->isNamed(); })
      .def("isPositional", [](Arg V) { return V->isPositional(); })
      .def("getName",
           [](Arg V) {
             if (!V->isNamed())
               throw py::value_error("Positional argument");
             return wrap(V.Ctx, V->getName());
           })
      .def("getIndex",
           [](Arg V) {
             if (!V->isPositional())
               throw py::value_error("Named argument");
             return V->getIndex();
           })
      .def("getValue", [](Arg V) { return wrap(V.Ctx, V->getValue()); });
  using Typed = View<TypedInit>;
  py::class_<View<AnonymousNameInit>, Typed>(M, "AnonymousNameInit")
      .def("getNameInit",
           [](View<AnonymousNameInit> V) {
             return wrap(V.Ctx, V->getNameInit());
           })
      .def("getValue", [](View<AnonymousNameInit> V) { return V->getValue(); });
  py::class_<View<FieldInit>, Typed>(M, "FieldInit")
      .def("getRecord",
           [](View<FieldInit> V) { return wrap(V.Ctx, V->getRecord()); })
      .def("getFieldName",
           [](View<FieldInit> V) { return wrap(V.Ctx, V->getFieldName()); });
  using Var = View<VarDefInit>;
  py::class_<Var, Typed>(M, "VarDefInit")
      .def("args_size", [](Var V) { return V->args_size(); })
      .def("args_empty", [](Var V) { return V->args_empty(); })
      .def("args",
           [](Var V) {
             InitVector Out;
             for (auto *P : V->args())
               Out.push_back(wrap(V.Ctx, P));
             return Out;
           })
      .def("getArg", [](Var V, unsigned I) {
        if (I >= V->args_size())
          throw py::index_error();
        return wrap(V.Ctx, V->getArg(I));
      });
  using Cond = View<CondOpInit>;
  py::class_<Cond, Typed>(M, "CondOpInit")
      .def("getNumConds", [](Cond V) { return V->getNumConds(); })
      .def("getValType", [](Cond V) { return wrap(V.Ctx, V->getValType()); })
      .def("case_size", [](Cond V) { return V->getNumConds(); })
      .def("case_empty", [](Cond V) { return !V->getNumConds(); })
      .def("val_size", [](Cond V) { return V->getNumConds(); })
      .def("val_empty", [](Cond V) { return !V->getNumConds(); })
      .def("getCond",
           [](Cond V, unsigned I) {
             if (I >= V->getNumConds())
               throw py::index_error();
             return wrap(V.Ctx, V->getCond(I));
           })
      .def("getVal",
           [](Cond V, unsigned I) {
             if (I >= V->getNumConds())
               throw py::index_error();
             return wrap(V.Ctx, V->getVal(I));
           })
      .def("getConds",
           [](Cond V) {
             InitVector Out;
             for (unsigned I = 0; I < V->getNumConds(); ++I)
               Out.push_back(wrap(V.Ctx, V->getCond(I)));
             return Out;
           })
      .def("getVals",
           [](Cond V) {
             InitVector Out;
             for (unsigned I = 0; I < V->getNumConds(); ++I)
               Out.push_back(wrap(V.Ctx, V->getVal(I)));
             return Out;
           })
      .def("getCondAndVals", [](Cond V) {
        py::list Out;
        for (unsigned I = 0; I < V->getNumConds(); ++I)
          Out.append(py::make_tuple(wrap(V.Ctx, V->getCond(I)),
                                    wrap(V.Ctx, V->getVal(I))));
        return Out;
      });
  py::class_<View<FoldOpInit>, Typed>(M, "FoldOpInit");
  py::class_<View<ExistsOpInit>, Typed>(M, "ExistsOpInit");
  py::class_<View<IsAOpInit>, Typed>(M, "IsAOpInit");
#if LLVM_VERSION_MAJOR >= 21
  py::class_<View<InstancesOpInit>, Typed>(M, "InstancesOpInit");
#endif
}
} // namespace tg
