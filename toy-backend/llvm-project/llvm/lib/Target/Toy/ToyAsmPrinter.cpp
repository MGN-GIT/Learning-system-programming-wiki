//===-- ToyAsmPrinter.cpp - Toy assembly printer --------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7 (AsmPrinter). The last CodeGen pass. The generic AsmPrinter emits
// sections, labels, globals and function headers; Toy only has to say how a
// single MachineInstr becomes an MCInst (ToyMCInstLower) and hand it to the
// MCStreamer, which prints it with ToyInstPrinter.
//
//   MachineInstr --ToyMCInstLower--> MCInst --MCAsmStreamer--> ToyInstPrinter
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/ToyMCTargetDesc.h"
#include "TargetInfo/ToyTargetInfo.h"
#include "Toy.h"
#include "ToyMCInstLower.h"
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

#define DEBUG_TYPE "asm-printer"

namespace {
class ToyAsmPrinter : public AsmPrinter {
public:
  static char ID;

  explicit ToyAsmPrinter(TargetMachine &TM,
                         std::unique_ptr<MCStreamer> Streamer)
      : AsmPrinter(TM, std::move(Streamer), ID) {}

  StringRef getPassName() const override { return "Toy Assembly Printer"; }

  void emitInstruction(const MachineInstr *MI) override {
    ToyMCInstLower Lower(OutContext, *this);
    MCInst Inst;
    Lower.lower(MI, Inst);
    EmitToStreamer(*OutStreamer, Inst);
  }
};
} // namespace

char ToyAsmPrinter::ID = 0;

INITIALIZE_PASS(ToyAsmPrinter, "toy-asm-printer", "Toy Assembly Printer",
                false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeToyAsmPrinter() {
  RegisterAsmPrinter<ToyAsmPrinter> X(getTheToyTarget());
}