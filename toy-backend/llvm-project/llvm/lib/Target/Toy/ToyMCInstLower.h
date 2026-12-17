//===-- ToyMCInstLower.h - MachineInstr -> MCInst ---------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7 (AsmPrinter side): the bridge from CodeGen (MachineInstr) to MC
// (MCInst). Registers and immediates copy straight across; symbolic operands
// (functions, globals, basic blocks) become MCSymbolRefExprs.
// See mc-wiki, "Data structures" and bringup-wiki, "AsmPrinter and MC".
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_TOYMCINSTLOWER_H
#define LLVM_LIB_TARGET_TOY_TOYMCINSTLOWER_H

namespace llvm {
class AsmPrinter;
class MCContext;
class MCInst;
class MCOperand;
class MCSymbol;
class MachineInstr;
class MachineOperand;

class ToyMCInstLower {
  MCContext &Ctx;
  AsmPrinter &Printer;

public:
  ToyMCInstLower(MCContext &Ctx, AsmPrinter &Printer)
      : Ctx(Ctx), Printer(Printer) {}

  void lower(const MachineInstr *MI, MCInst &OutMI) const;

private:
  MCOperand lowerSymbolOperand(const MachineOperand &MO, MCSymbol *Sym) const;
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_TOYMCINSTLOWER_H