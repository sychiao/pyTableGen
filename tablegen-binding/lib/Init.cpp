#include "Containers.h"
namespace tg {
py::object wrap(Owner C, const Init *P) {
  return dispatch<Init, BitInit, BitsInit, IntInit, StringInit, DefInit,
                  ListInit, DagInit, VarBitInit, VarInit, BinOpInit, UnOpInit,
                  TernOpInit, UnsetInit, TypedInit>(C, P);
}
void bindInit(py::module_ &M) {
  using Kind = decltype(std::declval<Init>().getKind());
  py::enum_<Kind>(M, "InitKind")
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
      .value("CAST", UnOpInit::CAST)
      .value("NOT", UnOpInit::NOT)
      .value("HEAD", UnOpInit::HEAD)
      .value("TAIL", UnOpInit::TAIL)
      .value("SIZE", UnOpInit::SIZE)
      .value("EMPTY", UnOpInit::EMPTY)
      .value("GETDAGOP", UnOpInit::GETDAGOP);
  py::enum_<BinOpInit::BinaryOp>(M, "BinaryOp")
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
  py::enum_<StringInit::StringFormat>(M, "StringFormat")
      .value("SF_String", StringInit::StringFormat::SF_String)
      .value("SF_Code", StringInit::StringFormat::SF_Code);
  py::class_<View<Init>>(M, "Init")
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
  using Dag = View<DagInit>;
  py::class_<Dag, View<TypedInit>>(M, "DagInit")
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
      .def("getOperand",
           [](View<UnOpInit> V) { return wrap(V.Ctx, V->getOperand()); });
  py::class_<View<TernOpInit>, View<OpInit>>(M, "TernOpInit")
      .def("getOpcode", [](View<TernOpInit> V) { return V->getOpcode(); })
      .def("getLHS",
           [](View<TernOpInit> V) { return wrap(V.Ctx, V->getLHS()); })
      .def("getMHS",
           [](View<TernOpInit> V) { return wrap(V.Ctx, V->getMHS()); })
      .def("getRHS",
           [](View<TernOpInit> V) { return wrap(V.Ctx, V->getRHS()); });
}
} // namespace tg
