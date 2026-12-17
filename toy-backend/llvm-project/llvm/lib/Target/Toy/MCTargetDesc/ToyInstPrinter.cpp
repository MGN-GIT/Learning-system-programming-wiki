//===-- ToyInstPrinter.cpp - Print Toy MCInsts as assembly ----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 3 (MC layer): the hand-written half of the instruction printer.
//
// The generated printInstruction() walks the AsmString of the instruction
// ("add\t$rd, $rs1, $rs2") and calls printOperand for each $operand, or the
// operand's PrintMethod (printMemOperand for `memop`).
//
//===----------------------------------------------------------------------===//

#include "ToyInstPrinter.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCRegister.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

#define DEBUG_TYPE "asm-printer"

// Pull in the TableGen-generated printInstruction(), getRegisterName(),
// getMnemonic() and printAliasInstr().
#define PRINT_ALIAS_INSTR
#include "ToyGenAsmWriter.inc"

void ToyInstPrinter::printInst(const MCInst *MI, uint64_t Address,
                               StringRef Annot, const MCSubtargetInfo &STI,
                               raw_ostream &O) {
  if (!printAliasInstr(MI, Address, O))
    printInstruction(MI, Address, O);
  printAnnotation(O, Annot);
}

void ToyInstPrinter::printRegName(raw_ostream &O, MCRegister Reg) {
  O << getRegisterName(Reg);
}

// Registers print by name (r0, sp, lr), immediates as decimal numbers, and
// symbolic operands (globals, functions, basic-block labels) as expressions.
void ToyInstPrinter::printOperand(const MCInst *MI, unsigned OpNo,
                                  raw_ostream &O) {
  const MCOperand &Op = MI->getOperand(OpNo);
  if (Op.isReg()) {
    printRegName(O, Op.getReg());
    return;
  }
  if (Op.isImm()) {
    O << Op.getImm();
    return;
  }
  assert(Op.isExpr() && "unknown operand kind in printOperand");
  MAI.printExpr(O, *Op.getExpr());
}

// A memop is two MCOperands: base register, then offset. Printed "off(base)",
// e.g. "lw r0, 8(sp)".
void ToyInstPrinter::printMemOperand(const MCInst *MI, unsigned OpNo,
                                     raw_ostream &O) {
  printOperand(MI, OpNo + 1, O); // offset
  O << '(';
  printOperand(MI, OpNo, O);     // base register
  O << ')';
}