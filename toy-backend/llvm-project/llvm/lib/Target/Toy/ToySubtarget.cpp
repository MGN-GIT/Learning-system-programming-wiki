//===-- ToySubtarget.cpp - Toy subtarget ----------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "ToySubtarget.h"
#include "llvm/Target/TargetMachine.h"

using namespace llvm;

#define DEBUG_TYPE "toy-subtarget"

#define GET_SUBTARGETINFO_TARGET_DESC
#define GET_SUBTARGETINFO_CTOR
#include "ToyGenSubtargetInfo.inc"

// Member order matters: InstrInfo (which owns RegisterInfo) is constructed
// before TLInfo, whose constructor calls getRegisterInfo().
ToySubtarget::ToySubtarget(const Triple &TT, StringRef CPU, StringRef FS,
                           const TargetMachine &TM)
    : ToyGenSubtargetInfo(TT, CPU.empty() ? "generic" : CPU,
                          /*TuneCPU=*/CPU.empty() ? "generic" : CPU, FS),
      InstrInfo(*this), FrameLowering(*this), TLInfo(TM, *this) {}