//===-- ToyRegisterInfo.cpp - Toy register information --------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7: register policy and frame-index elimination.
//
// Toy keeps the frame simple: there is no frame pointer, every stack object is
// addressed relative to SP, and the outgoing-argument area is reserved in the
// prologue (hasReservedCallFrame), so SP never moves inside the function body.
//
//===----------------------------------------------------------------------===//

#include "ToyRegisterInfo.h"
#include "MCTargetDesc/ToyMCTargetDesc.h"
#include "ToyFrameLowering.h"
#include "ToySubtarget.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"

#define GET_REGINFO_TARGET_DESC
#include "ToyGenRegisterInfo.inc"

using namespace llvm;

// LR is the return-address register.
ToyRegisterInfo::ToyRegisterInfo() : ToyGenRegisterInfo(Toy::LR) {}

// CSR_Toy in ToyCallingConv.td: lr, r8-r11. PEI saves the ones a function
// actually writes.
const MCPhysReg *
ToyRegisterInfo::getCalleeSavedRegs(const MachineFunction * /*MF*/) const {
  return CSR_Toy_SaveList;
}

// Attached to every CALL as a register-mask operand: registers *not* in the
// mask are clobbered by the call (r0-r7, r12-r15).
const uint32_t *
ToyRegisterInfo::getCallPreservedMask(const MachineFunction & /*MF*/,
                                      CallingConv::ID /*CC*/) const {
  return CSR_Toy_RegMask;
}

// SP is the stack pointer. LR is handled by hand: CALL writes it and RET
// reads it, so it must never be handed out by the register allocator.
BitVector ToyRegisterInfo::getReservedRegs(const MachineFunction &MF) const {
  BitVector Reserved(getNumRegs());
  Reserved.set(Toy::SP);
  Reserved.set(Toy::LR);
  return Reserved;
}

// Replace a frame index with SP + offset.
//
// Before PEI, loads/stores look like   LW %r, %stack.0, 4
//                       or ADDI      ADDI %r, %stack.0, 0   (address of a local)
// i.e. the frame index is operand FIOperandNum and the immediate after it is
// an extra offset. After this function:  LW %r, $sp, <obj offset + 4>.
bool ToyRegisterInfo::eliminateFrameIndex(MachineBasicBlock::iterator II,
                                          int SPAdj, unsigned FIOperandNum,
                                          RegScavenger * /*RS*/) const {
  MachineInstr &MI = *II;
  MachineFunction &MF = *MI.getParent()->getParent();
  const MachineFrameInfo &MFI = MF.getFrameInfo();

  int FI = MI.getOperand(FIOperandNum).getIndex();

  // Object offsets are relative to the incoming SP (stack grows down, so they
  // are negative). After the prologue SP is StackSize lower.
  int64_t Offset = MFI.getObjectOffset(FI) + MFI.getStackSize() + SPAdj +
                   MI.getOperand(FIOperandNum + 1).getImm();

  if (!isInt<16>(Offset))
    report_fatal_error("Toy: stack frame too large (offset does not fit in "
                       "16 bits)");

  MI.getOperand(FIOperandNum).ChangeToRegister(Toy::SP, /*isDef=*/false);
  MI.getOperand(FIOperandNum + 1).ChangeToImmediate(Offset);
  return false; // the instruction was not deleted
}

Register ToyRegisterInfo::getFrameRegister(const MachineFunction &) const {
  return Toy::SP;
}