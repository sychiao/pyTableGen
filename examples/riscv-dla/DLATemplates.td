// Include after RISCV.td. Python supplies all concrete definitions.
class DLAReg<bits<3> enc, string asmName> : Register<asmName> {
  let Namespace = "RISCV";
  let HWEncoding = 0;
  let HWEncoding{2-0} = enc;
}

class DLARegisterClass<list<Register> regs>
    : RegisterClass<"RISCV", [v16i32], 512, (add regs)>;

class DLAInst<bits<7> opc, bits<3> fn, string mnemonic,
              dag outputs, dag inputs, string operands>
    : RVInst<outputs, inputs, mnemonic, operands, [], InstFormatR> {
  let Predicates = [IsRV32];
  let DecoderNamespace = "Xdla";
  let hasSideEffects = 0;
  let mayLoad = 0;
  let mayStore = 0;
  let Inst{31-25} = 0;
  let Inst{14-12} = fn;
  let Inst{6-0} = opc;
}

class DLASet<RegisterClass mr, bits<7> opc, bits<3> fn, string mnemonic>
    : DLAInst<opc, fn, mnemonic, (outs mr:$md),
              (ins mr:$old, GPR:$rs1, uimm4:$idx), "$md, $rs1, $idx"> {
  let Constraints = "$md = $old";
  bits<3> md;
  bits<5> rs1;
  bits<4> idx;
  let Inst{24} = 0;
  let Inst{23-20} = idx;
  let Inst{19-15} = rs1;
  let Inst{11-10} = 0;
  let Inst{9-7} = md;
}

class DLAGet<RegisterClass mr, bits<7> opc, bits<3> fn, string mnemonic>
    : DLAInst<opc, fn, mnemonic, (outs GPR:$rd),
              (ins mr:$ms1, uimm4:$idx), "$rd, $ms1, $idx"> {
  bits<5> rd;
  bits<3> ms1;
  bits<4> idx;
  let Inst{24} = 0;
  let Inst{23-20} = idx;
  let Inst{19-18} = 0;
  let Inst{17-15} = ms1;
  let Inst{11-7} = rd;
}

class DLAZero<RegisterClass mr, bits<7> opc, bits<3> fn, string mnemonic>
    : DLAInst<opc, fn, mnemonic, (outs mr:$md), (ins), "$md"> {
  bits<3> md;
  let Inst{24-15} = 0;
  let Inst{11-10} = 0;
  let Inst{9-7} = md;
}

class DLABinary<RegisterClass mr, bits<7> opc, bits<3> fn, string mnemonic,
                bit accumulate>
    : DLAInst<opc, fn, mnemonic, (outs mr:$md),
              !if(accumulate, (ins mr:$old, mr:$ms1, mr:$ms2),
                              (ins mr:$ms1, mr:$ms2)), "$md, $ms1, $ms2"> {
  let Constraints = !if(accumulate, "$md = $old", "");
  bits<3> md;
  bits<3> ms1;
  bits<3> ms2;
  let Inst{24-23} = 0;
  let Inst{22-20} = ms2;
  let Inst{19-18} = 0;
  let Inst{17-15} = ms1;
  let Inst{11-10} = 0;
  let Inst{9-7} = md;
}
