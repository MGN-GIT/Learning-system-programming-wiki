//===-- ToyMCTargetDesc.h - Toy target descriptions -------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 3 (MC layer): makes the TableGen-generated enums visible to the rest of
// the backend:
//   Toy::R0 ... Toy::LR        (ToyGenRegisterInfo.inc,  GET_REGINFO_ENUM)
//   Toy::ADD, Toy::LW, ...     (ToyGenInstrInfo.inc,     GET_INSTRINFO_ENUM)
//   subtarget feature bits     (ToyGenSubtargetInfo.inc, GET_SUBTARGETINFO_ENUM)
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_MCTARGETDESC_TOYMCTARGETDESC_H
#define LLVM_LIB_TARGET_TOY_MCTARGETDESC_TOYMCTARGETDESC_H

#define GET_REGINFO_ENUM
#include "ToyGenRegisterInfo.inc"

#define GET_INSTRINFO_ENUM
#define GET_INSTRINFO_MC_HELPER_DECLS
#include "ToyGenInstrInfo.inc"

#define GET_SUBTARGETINFO_ENUM
#include "ToyGenSubtargetInfo.inc"

#endif // LLVM_LIB_TARGET_TOY_MCTARGETDESC_TOYMCTARGETDESC_H