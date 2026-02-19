#pragma once

#include <pybind11/pybind11.h>
#include <llvm/TableGen/SetTheory.h>
#include <llvm/TableGen/Record.h>
#include <memory>
#include <string>

namespace py = pybind11;

class PySetTheory {
public:
  PySetTheory();

  static PySetTheory borrowed(llvm::SetTheory *S);

  py::object expand(llvm::Record *Set) const;

  void addFieldExpander(const std::string &ClassName,
                        const std::string &FieldName) const;

  void addExpander(const std::string &ClassName, py::object ExpanderOrType,
                   py::args CtorArgs, py::kwargs CtorKwargs) const;

  llvm::SetTheory &get() const;

  static std::string inferExpanderName(py::object ExpanderOrType,
                                       py::object Instance);

private:
  explicit PySetTheory(llvm::SetTheory *S);

  std::shared_ptr<llvm::SetTheory> Owned;
  llvm::SetTheory *ST;
};

class PyExpander : public llvm::SetTheory::Expander {
private:
  void anchor() override;

public:
  ~PyExpander() override = default;
  void expand(llvm::SetTheory &ST, llvm::Record *Rec,
              llvm::SetTheory::RecSet &Elts) override;
};

using PySetTheoryClass = py::class_<PySetTheory>;
using PyExpanderClass =
    py::class_<llvm::SetTheory::Expander, PyExpander,
               std::shared_ptr<llvm::SetTheory::Expander>>;
