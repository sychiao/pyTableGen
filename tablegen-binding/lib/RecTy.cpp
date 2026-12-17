#include "Containers.h"
namespace tg {
py::object wrap(Owner C, const RecTy *P) {
  return dispatch<RecTy, BitRecTy, BitsRecTy, DagRecTy, IntRecTy, ListRecTy,
                  RecordRecTy, StringRecTy>(C, P);
}
void bindTypes(py::module_ &M) {
  py::enum_<RecTy::RecTyKind>(M, "RecTyKind")
      .value("BitRecTyKind", RecTy::RecTyKind::BitRecTyKind)
      .value("BitsRecTyKind", RecTy::RecTyKind::BitsRecTyKind)
      .value("IntRecTyKind", RecTy::RecTyKind::IntRecTyKind)
      .value("StringRecTyKind", RecTy::RecTyKind::StringRecTyKind)
      .value("ListRecTyKind", RecTy::RecTyKind::ListRecTyKind)
      .value("DagRecTyKind", RecTy::RecTyKind::DagRecTyKind)
      .value("RecordRecTyKind", RecTy::RecTyKind::RecordRecTyKind);
  using Type = View<RecTy>;
  py::class_<Type>(M, "RecTy")
      .def("getListTy",
           [](Type T) {
             return wrap(T.Ctx, const_cast<RecTy *>(T.Ptr)->getListTy());
           })
      .def("getRecTyKind", [](Type T) { return T->getRecTyKind(); })
      .def("getRecordKeeper", [](Type T) { return T.Ctx; })
      .def("getAsString", [](Type T) { return T->getAsString(); })
      .def("typeIsConvertibleTo",
           [](Type T, Type U) { return T->typeIsConvertibleTo(U.Ptr); })
      .def("typeIsA", [](Type T, Type U) { return T->typeIsA(U.Ptr); });
  py::class_<View<BitRecTy>, Type>(M, "BitRecTy");
  py::class_<View<BitsRecTy>, Type>(M, "BitsRecTy")
      .def("getNumBits", [](View<BitsRecTy> T) { return T->getNumBits(); });
  py::class_<View<IntRecTy>, Type>(M, "IntRecTy");
  py::class_<View<DagRecTy>, Type>(M, "DagRecTy");
  py::class_<View<StringRecTy>, Type>(M, "StringRecTy");
  py::class_<View<ListRecTy>, Type>(M, "ListRecTy")
      .def("getElementType",
           [](View<ListRecTy> T) { return wrap(T.Ctx, T->getElementType()); });
  py::class_<View<RecordRecTy>, Type>(M, "RecordRecTy")
      .def("getClasses",
           [](View<RecordRecTy> T) {
             RecordVector Out;
             for (auto *R : T->getClasses())
               Out.emplace_back(T.Ctx, R);
             return Out;
           })
      .def("isSubClassOf", [](View<RecordRecTy> T, RecordView R) {
        return T.Ctx == R.Ctx && R->isClass() &&
               T->isSubClassOf(R.Ctx->Records.getClass(R->getName()));
      });
}
} // namespace tg
