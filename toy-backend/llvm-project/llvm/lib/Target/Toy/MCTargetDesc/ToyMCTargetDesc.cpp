//===-- ToyMCTargetDesc.cpp - Toy target descriptions ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 3 (MC layer): registers the MC factories with the Toy Target.
//
// CodeGenTargetMachineImpl::initAsmInfo() calls these factories to build the
// MCRegisterInfo, MCInstrInfo, MCSubtargetInfo and MCAsmInfo for Toy. When
// llc prints assembly, the MCInstPrinter factory is used to print each MCInst.
//
// Toy registers no code emitter or asm backend, so it supports only
// -filetype=asm (the default). See mc-wiki, "MC checklist", for what object
// file output would need.
//
//===----------------------------------------------------------------------===//

#include "ToyMCTargetDesc.h"
#include "ToyInstPrinter.h"
#include "ToyMCAsmInfo.h"
#include "TargetInfo/ToyTargetInfo.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"
#include "llvm/TargetParser/Triple.h"

#define GET_INSTRINFO_MC_DESC
#include "ToyGenInstrInfo.inc"

#define GET_SUBTARGETINFO_MC_DESC
#include "ToyGenSubtargetInfo.inc"

#define GET_REGINFO_MC_DESC
#include "ToyGenRegisterInfo.inc"

using namespace llvm;

static MCInstrInfo *createToyMCInstrInfo() {
  MCInstrInfo *X = new MCInstrInfo();
  InitToyMCInstrInfo(X);
  return X;
}

static MCRegisterInfo *createToyMCRegisterInfo(const Triple & /*TT*/) {
  MCRegisterInfo *X = new MCRegisterInfo();
  // LR holds the return address.
  InitToyMCRegisterInfo(X, Toy::LR);
  return X;
}

static MCSubtargetInfo *createToyMCSubtargetInfo(const Triple &TT,
                                                 StringRef CPU, StringRef FS) {
  if (CPU.empty())
    CPU = "generic";
  return createToyMCSubtargetInfoImpl(TT, CPU, /*TuneCPU=*/CPU, FS);
}

static MCInstPrinter *createToyMCInstPrinter(const Triple & /*T*/,
                                             unsigned SyntaxVariant,
                                             const MCAsmInfo &MAI,
                                             const MCInstrInfo &MII,
                                             const MCRegisterInfo &MRI) {
  if (SyntaxVariant != 0)
    return nullptr;
  return new ToyInstPrinter(MAI, MII, MRI);
}

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeToyTargetMC() {
  Target &T = getTheToyTarget();
  RegisterMCAsmInfo<ToyMCAsmInfo> X(T);
  TargetRegistry::RegisterMCInstrInfo(T, createToyMCInstrInfo);
  TargetRegistry::RegisterMCRegInfo(T, createToyMCRegisterInfo);
  TargetRegistry::RegisterMCSubtargetInfo(T, createToyMCSubtargetInfo);
  TargetRegistry::RegisterMCInstPrinter(T, createToyMCInstPrinter);
}