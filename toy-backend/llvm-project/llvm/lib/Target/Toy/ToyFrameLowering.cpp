//===-- ToyFrameLowering.cpp - Toy stack frame layout ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7: prologue / epilogue for Toy.
//
// Order inside PrologEpilogInserter:
//   1. determineCalleeSaves        (which of lr, r8-r11 to save)
//   2. spill/restore CSRs          (SW/LW via storeRegToStackSlot)
//   3. calculateFrameObjectOffsets (StackSize = locals + CSRs + call frame)
//   4. emitPrologue / emitEpilogue (this file)
//   5. eliminateFrameIndex         (ToyRegisterInfo.cpp)
//
//===----------------------------------------------------------------------===//

#include "ToyFrameLowering.h"
#include "MCTargetDesc/ToyMCTargetDesc.h"
#include "ToyInstrInfo.h"
#include "ToySubtarget.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

// Emit "sp = sp + Amount" before MBBI. Small amounts fit ADDI's 16-bit
// immediate; larger ones go through r12 (caller-saved, never an argument or
// return register, so it is free at function entry and exit).
static void adjustSP(MachineBasicBlock &MBB, MachineBasicBlock::iterator MBBI,
                     const DebugLoc &DL, const TargetInstrInfo &TII,
                     int64_t Amount, MachineInstr::MIFlag Flag) {
  if (Amount == 0)
    return;
  if (isInt<16>(Amount)) {
    BuildMI(MBB, MBBI, DL, TII.get(Toy::ADDI), Toy::SP)
        .addReg(Toy::SP)
        .addImm(Amount)
        .setMIFlag(Flag);
    return;
  }
  BuildMI(MBB, MBBI, DL, TII.get(Toy::LI), Toy::R12)
      .addImm(Amount)
      .setMIFlag(Flag);
  BuildMI(MBB, MBBI, DL, TII.get(Toy::ADD), Toy::SP)
      .addReg(Toy::SP)
      .addReg(Toy::R12, RegState::Kill)
      .setMIFlag(Flag);
}

void ToyFrameLowering::emitPrologue(MachineFunction &MF,
                                    MachineBasicBlock &MBB) const {
  MachineFrameInfo &MFI = MF.getFrameInfo();
  const TargetInstrInfo &TII = *STI.getInstrInfo();

  // Keep SP 8-byte aligned, even in leaf functions.
  uint64_t StackSize = alignTo(MFI.getStackSize(), getStackAlign());
  MFI.setStackSize(StackSize);

  MachineBasicBlock::iterator MBBI = MBB.begin();
  DebugLoc DL = MBBI != MBB.end() ? MBBI->getDebugLoc() : DebugLoc();
  adjustSP(MBB, MBBI, DL, TII, -(int64_t)StackSize, MachineInstr::FrameSetup);
}

void ToyFrameLowering::emitEpilogue(MachineFunction &MF,
                                    MachineBasicBlock &MBB) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  const TargetInstrInfo &TII = *STI.getInstrInfo();

  // Insert just before the RET (after the callee-saved register reloads).
  MachineBasicBlock::iterator MBBI = MBB.getFirstTerminator();
  DebugLoc DL = MBBI != MBB.end() ? MBBI->getDebugLoc() : DebugLoc();
  adjustSP(MBB, MBBI, DL, TII, (int64_t)MFI.getStackSize(),
           MachineInstr::FrameDestroy);
}

// With a reserved call frame the call-frame pseudos do nothing: delete them.
MachineBasicBlock::iterator ToyFrameLowering::eliminateCallFramePseudoInstr(
    MachineFunction &MF, MachineBasicBlock &MBB,
    MachineBasicBlock::iterator I) const {
  return MBB.erase(I);
}

void ToyFrameLowering::determineCalleeSaves(MachineFunction &MF,
                                            BitVector &SavedRegs,
                                            RegScavenger *RS) const {
  // Default: save every callee-saved register the function writes.
  TargetFrameLowering::determineCalleeSaves(MF, SavedRegs, RS);
  // CALL overwrites LR, and RET needs the original value back.
  if (MF.getFrameInfo().hasCalls())
    SavedRegs.set(Toy::LR);
}