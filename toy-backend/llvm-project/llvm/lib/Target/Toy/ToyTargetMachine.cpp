//===-- ToyTargetMachine.cpp - Toy target machine -------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 4 (TargetMachine + PassConfig).
//
// LLVMInitializeToyTarget() is called by llc (through InitializeAllTargets)
// and attaches ToyTargetMachine to the "toy" Target registered in
// TargetInfo/ToyTargetInfo.cpp.
//
// The only pass Toy *must* add is its instruction selector; the generic
// TargetPassConfig supplies everything else (legalization, scheduling,
// register allocation, PEI, branch folding, ...).
//
//===----------------------------------------------------------------------===//

#include "ToyTargetMachine.h"
#include "TargetInfo/ToyTargetInfo.h"
#include "Toy.h"
#include "llvm/CodeGen/Passes.h"
#include "llvm/CodeGen/TargetLoweringObjectFileImpl.h"
#include "llvm/CodeGen/TargetPassConfig.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/PassRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeToyTarget() {
  RegisterTargetMachine<ToyTargetMachine> X(getTheToyTarget());
  PassRegistry &PR = *PassRegistry::getPassRegistry();
  initializeToyDAGToDAGISelLegacyPass(PR);
  initializeToyAsmPrinterPass(PR);
}

// The data layout from bringup-wiki's Toy machine:
//   e        little endian
//   m:e      ELF name mangling (.L private labels)
//   p:32:32  32-bit pointers, 32-bit aligned
//   i64:64   i64 is 8-byte aligned
//   n32      native integer width is 32 bits
//   S64      stack is 8-byte aligned
// Toy has no Triple::ArchType, so Triple::computeDataLayout() would return ""
// (64-bit pointers). The explicit-layout constructor added to
// CodeGenTargetMachineImpl for this backend takes the string directly.
static constexpr const char *ToyDataLayout = "e-m:e-p:32:32-i64:64-n32-S64";

ToyTargetMachine::ToyTargetMachine(const Target &T, const Triple &TT,
                                   StringRef CPU, StringRef FS,
                                   const TargetOptions &Options,
                                   std::optional<Reloc::Model> RM,
                                   std::optional<CodeModel::Model> CM,
                                   CodeGenOptLevel OL, bool /*JIT*/)
    : CodeGenTargetMachineImpl(T, ToyDataLayout, TT, CPU, FS, Options,
                               RM.value_or(Reloc::Static),
                               getEffectiveCodeModel(CM, CodeModel::Small), OL),
      TLOF(std::make_unique<TargetLoweringObjectFileELF>()),
      Subtarget(TT, CPU, FS, *this) {
  // Build MCAsmInfo, MCRegisterInfo, ... from the factories registered in
  // MCTargetDesc/ToyMCTargetDesc.cpp.
  initAsmInfo();
}

ToyTargetMachine::~ToyTargetMachine() = default;

namespace {
class ToyPassConfig : public TargetPassConfig {
public:
  ToyPassConfig(ToyTargetMachine &TM, PassManagerBase &PM)
      : TargetPassConfig(TM, PM) {}

  ToyTargetMachine &getToyTargetMachine() const {
    return getTM<ToyTargetMachine>();
  }

  // LLVM IR -> MachineInstr via SelectionDAG (ToyISelDAGToDAG.cpp).
  bool addInstSelector() override {
    addPass(createToyISelDag(getToyTargetMachine()));
    return false;
  }
};
} // namespace

TargetPassConfig *ToyTargetMachine::createPassConfig(PassManagerBase &PM) {
  return new ToyPassConfig(*this, PM);
}