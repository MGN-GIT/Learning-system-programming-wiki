//===-- ToyRegisterInfo.h - Toy register information ------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7 (registers in CodeGen): the hand-written half of TargetRegisterInfo.
// The generated ToyGenRegisterInfo (from ToyRegisterInfo.td) supplies register
// classes, names and pressure sets; this class adds the policy:
//   - which registers the allocator may never touch (getReservedRegs)
//   - which registers a function must preserve (getCalleeSavedRegs)
//   - which registers survive a call (getCallPreservedMask)
//   - how to turn an abstract frame index into "offset(sp)"
//     (eliminateFrameIndex), after PEI has laid out the frame.
// See regalloc-wiki, "TargetRegisterInfo hooks".
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_TOYREGISTERINFO_H
#define LLVM_LIB_TARGET_TOY_TOYREGISTERINFO_H

#include "llvm/CodeGen/TargetRegisterInfo.h"

#define GET_REGINFO_HEADER
#include "ToyGenRegisterInfo.inc"

namespace llvm {

struct ToyRegisterInfo : public ToyGenRegisterInfo {
  ToyRegisterInfo();

  const MCPhysReg *getCalleeSavedRegs(const MachineFunction *MF) const override;
  const uint32_t *getCallPreservedMask(const MachineFunction &MF,
                                       CallingConv::ID CC) const override;
  BitVector getReservedRegs(const MachineFunction &MF) const override;

  bool eliminateFrameIndex(MachineBasicBlock::iterator II, int SPAdj,
                           unsigned FIOperandNum,
                           RegScavenger *RS = nullptr) const override;

  Register getFrameRegister(const MachineFunction &MF) const override;
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_TOYREGISTERINFO_H