//===-- ToyMCAsmInfo.cpp - Toy assembly syntax ----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 3: assembly syntax for Toy. The output looks like ordinary GNU-style
// ELF assembly ("#" comments, ".L" local labels), with Toy mnemonics.
//
//===----------------------------------------------------------------------===//

#include "ToyMCAsmInfo.h"
#include "llvm/TargetParser/Triple.h"

using namespace llvm;

ToyMCAsmInfo::ToyMCAsmInfo(const Triple &TT, const MCTargetOptions &Options)
    : MCAsmInfoELF(TT, Options) {
  IsLittleEndian = true;          // matches the "e" in the data layout
  CodePointerSize = 4;            // 32-bit machine
  CalleeSaveStackSlotSize = 4;
  CommentString = "#";
  InternalSymbolPrefix = ".L";    // local labels: .LBB0_1
  MinInstAlignment = 4;
  SupportsDebugInformation = false;
}
