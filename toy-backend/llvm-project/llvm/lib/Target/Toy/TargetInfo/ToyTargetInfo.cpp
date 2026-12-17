//===-- ToyTargetInfo.cpp - Toy target registration ----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 1 of the Toy bring-up (bringup-wiki, "A Minimal Toy Target").
//
// This is the smallest piece of a backend: it gives the target a name in the
// TargetRegistry. Every other library (MC, CodeGen) attaches its factories to
// the Target object returned by getTheToyTarget().
//
// Toy has no Triple::ArchType of its own (that would mean editing Triple.h,
// which almost every LLVM file includes). Instead the target is found by name:
//   llc -march=toy   ->  TargetRegistry::lookupTarget("toy", ...)
// The arch-match callback therefore always returns false, so Toy never claims
// a triple and cannot change how other triples are resolved.
//
//===----------------------------------------------------------------------===//

#include "TargetInfo/ToyTargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

Target &llvm::getTheToyTarget() {
  static Target TheToyTarget;
  return TheToyTarget;
}

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeToyTargetInfo() {
  TargetRegistry::RegisterTarget(
      getTheToyTarget(), /*Name=*/"toy",
      /*ShortDesc=*/"Toy 32-bit RISC (tutorial backend)",
      /*BackendName=*/"Toy",
      /*ArchMatchFn=*/[](Triple::ArchType) { return false; },
      /*HasJIT=*/false);
}