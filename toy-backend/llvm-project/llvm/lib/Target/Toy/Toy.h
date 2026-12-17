//===-- Toy.h - Top-level interface for the Toy backend --------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Entry points shared between the Toy CodeGen files: the instruction
// selector pass (ToyISelDAGToDAG.cpp) and the asm printer pass
// (ToyAsmPrinter.cpp), plus their legacy-pass-manager initializers, which
// ToyTargetMachine.cpp calls from LLVMInitializeToyTarget().
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_TOY_H
#define LLVM_LIB_TARGET_TOY_TOY_H

#include "MCTargetDesc/ToyMCTargetDesc.h"

namespace llvm {
class FunctionPass;
class PassRegistry;
class ToyTargetMachine;

FunctionPass *createToyISelDag(ToyTargetMachine &TM);

void initializeToyDAGToDAGISelLegacyPass(PassRegistry &);
void initializeToyAsmPrinterPass(PassRegistry &);
} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_TOY_H