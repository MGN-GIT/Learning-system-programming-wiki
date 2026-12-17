//===-- ToyFrameLowering.h - Toy stack frame layout -------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7 (frame lowering). Called by PrologEpilogInserter (PEI) after register
// allocation. See frame-wiki, "TargetFrameLowering hooks" and "The PEI pass".
//
// Toy's frame (stack grows down, 8-byte aligned, no frame pointer):
//
//      incoming SP -> +---------------------------+
//                     | incoming stack args (>4)  |  fixed objects, offset >= 0
//                     +---------------------------+
//                     | callee-saved regs (lr...) |
//                     | locals and spill slots    |
//                     | outgoing call args        |  reserved call frame
//    SP after prologue+---------------------------+
//
// The prologue is a single "addi sp, sp, -N", the epilogue "addi sp, sp, N".
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_TOYFRAMELOWERING_H
#define LLVM_LIB_TARGET_TOY_TOYFRAMELOWERING_H

#include "llvm/CodeGen/TargetFrameLowering.h"

namespace llvm {

class ToySubtarget;

class ToyFrameLowering : public TargetFrameLowering {
  const ToySubtarget &STI;

public:
  explicit ToyFrameLowering(const ToySubtarget &STI)
      : TargetFrameLowering(StackGrowsDown, /*StackAlignment=*/Align(8),
                            /*LocalAreaOffset=*/0),
        STI(STI) {}

  void emitPrologue(MachineFunction &MF, MachineBasicBlock &MBB) const override;
  void emitEpilogue(MachineFunction &MF, MachineBasicBlock &MBB) const override;

  // The outgoing argument area is part of the fixed frame, so SP does not move
  // around calls and ADJCALLSTACKDOWN/UP can simply be deleted.
  bool hasReservedCallFrame(const MachineFunction &) const override {
    return true;
  }
  MachineBasicBlock::iterator
  eliminateCallFramePseudoInstr(MachineFunction &MF, MachineBasicBlock &MBB,
                                MachineBasicBlock::iterator I) const override;

  // Make sure LR is saved in any function that makes a call.
  void determineCalleeSaves(MachineFunction &MF, BitVector &SavedRegs,
                            RegScavenger *RS = nullptr) const override;

protected:
  // No frame pointer: everything is addressed relative to SP.
  bool hasFPImpl(const MachineFunction &) const override { return false; }
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_TOYFRAMELOWERING_H