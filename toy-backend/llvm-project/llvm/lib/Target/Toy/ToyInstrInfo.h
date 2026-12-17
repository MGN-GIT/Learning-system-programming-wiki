//===-- ToyInstrInfo.h - Toy instruction information ------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7/9 (TargetInstrInfo hooks). The generated ToyGenInstrInfo knows every
// opcode's operands and flags; these hooks teach target-independent passes
// how to *create* Toy instructions:
//   copyPhysReg            - register-to-register copy (COPY -> MV)
//   storeRegToStackSlot    - spill     (register allocator, PEI)
//   loadRegFromStackSlot   - reload
//   analyzeBranch & co.    - let BranchFolding / block placement rewrite
//                            branches at -O2
// See regalloc-wiki, "TargetInstrInfo hooks".
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_TOYINSTRINFO_H
#define LLVM_LIB_TARGET_TOY_TOYINSTRINFO_H

#include "MCTargetDesc/ToyMCTargetDesc.h"
#include "ToyRegisterInfo.h"
#include "llvm/CodeGen/TargetInstrInfo.h"

#define GET_INSTRINFO_HEADER
#include "ToyGenInstrInfo.inc"

namespace llvm {

class ToySubtarget;

class ToyInstrInfo : public ToyGenInstrInfo {
  const ToyRegisterInfo RI;

public:
  explicit ToyInstrInfo(const ToySubtarget &STI);

  const ToyRegisterInfo &getRegisterInfo() const { return RI; }

  void copyPhysReg(MachineBasicBlock &MBB, MachineBasicBlock::iterator MI,
                   const DebugLoc &DL, Register DestReg, Register SrcReg,
                   bool KillSrc, bool RenamableDest = false,
                   bool RenamableSrc = false) const override;

  void storeRegToStackSlot(
      MachineBasicBlock &MBB, MachineBasicBlock::iterator MI, Register SrcReg,
      bool IsKill, int FrameIndex, const TargetRegisterClass *RC,
      Register VReg,
      MachineInstr::MIFlag Flags = MachineInstr::NoFlags) const override;

  void loadRegFromStackSlot(
      MachineBasicBlock &MBB, MachineBasicBlock::iterator MI, Register DestReg,
      int FrameIndex, const TargetRegisterClass *RC, Register VReg,
      unsigned SubReg = 0,
      MachineInstr::MIFlag Flags = MachineInstr::NoFlags) const override;

  Register isLoadFromStackSlot(const MachineInstr &MI,
                               int &FrameIndex) const override;
  Register isStoreToStackSlot(const MachineInstr &MI,
                              int &FrameIndex) const override;

  // Branch analysis. A condition is encoded as two operands:
  //   Cond[0] = immediate holding the branch opcode (Toy::BNEZ / Toy::BEQZ)
  //   Cond[1] = the register being tested
  bool analyzeBranch(MachineBasicBlock &MBB, MachineBasicBlock *&TBB,
                     MachineBasicBlock *&FBB,
                     SmallVectorImpl<MachineOperand> &Cond,
                     bool AllowModify) const override;
  unsigned removeBranch(MachineBasicBlock &MBB,
                        int *BytesRemoved = nullptr) const override;
  unsigned insertBranch(MachineBasicBlock &MBB, MachineBasicBlock *TBB,
                        MachineBasicBlock *FBB, ArrayRef<MachineOperand> Cond,
                        const DebugLoc &DL,
                        int *BytesAdded = nullptr) const override;
  bool
  reverseBranchCondition(SmallVectorImpl<MachineOperand> &Cond) const override;
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_TOYINSTRINFO_H