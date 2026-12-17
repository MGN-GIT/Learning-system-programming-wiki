//===-- ToyInstrInfo.cpp - Toy instruction information --------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 7/9: TargetInstrInfo hooks for Toy.
//
//===----------------------------------------------------------------------===//

#include "ToyInstrInfo.h"
#include "ToySubtarget.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineMemOperand.h"
#include "llvm/Support/ErrorHandling.h"

#define GET_INSTRINFO_CTOR_DTOR
#include "ToyGenInstrInfo.inc"

using namespace llvm;

// ADJCALLSTACKDOWN/UP are the call-frame setup/destroy pseudos: PEI calls
// eliminateCallFramePseudoInstr on them.
ToyInstrInfo::ToyInstrInfo(const ToySubtarget &STI)
    : ToyGenInstrInfo(STI, RI, Toy::ADJCALLSTACKDOWN, Toy::ADJCALLSTACKUP),
      RI() {}

// COPY between two GPRs  ->  mv rd, rs
void ToyInstrInfo::copyPhysReg(MachineBasicBlock &MBB,
                               MachineBasicBlock::iterator MI,
                               const DebugLoc &DL, Register DestReg,
                               Register SrcReg, bool KillSrc,
                               bool /*RenamableDest*/,
                               bool /*RenamableSrc*/) const {
  if (!Toy::GPRRegClass.contains(DestReg, SrcReg))
    llvm_unreachable("Toy: cannot copy between these registers");
  BuildMI(MBB, MI, DL, get(Toy::MV), DestReg)
      .addReg(SrcReg, getKillRegState(KillSrc));
}

// Spill: sw rs, 0(<frame index>). eliminateFrameIndex later rewrites the frame
// index into an SP-relative offset.
void ToyInstrInfo::storeRegToStackSlot(MachineBasicBlock &MBB,
                                       MachineBasicBlock::iterator MI,
                                       Register SrcReg, bool IsKill, int FI,
                                       const TargetRegisterClass * /*RC*/,
                                       Register /*VReg*/,
                                       MachineInstr::MIFlag Flags) const {
  DebugLoc DL = MI != MBB.end() ? MI->getDebugLoc() : DebugLoc();
  MachineFunction &MF = *MBB.getParent();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  MachineMemOperand *MMO = MF.getMachineMemOperand(
      MachinePointerInfo::getFixedStack(MF, FI), MachineMemOperand::MOStore,
      MFI.getObjectSize(FI), MFI.getObjectAlign(FI));
  BuildMI(MBB, MI, DL, get(Toy::SW))
      .addReg(SrcReg, getKillRegState(IsKill))
      .addFrameIndex(FI)
      .addImm(0)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}

// Reload: lw rd, 0(<frame index>)
void ToyInstrInfo::loadRegFromStackSlot(MachineBasicBlock &MBB,
                                        MachineBasicBlock::iterator MI,
                                        Register DestReg, int FI,
                                        const TargetRegisterClass * /*RC*/,
                                        Register /*VReg*/, unsigned /*SubReg*/,
                                        MachineInstr::MIFlag Flags) const {
  DebugLoc DL = MI != MBB.end() ? MI->getDebugLoc() : DebugLoc();
  MachineFunction &MF = *MBB.getParent();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  MachineMemOperand *MMO = MF.getMachineMemOperand(
      MachinePointerInfo::getFixedStack(MF, FI), MachineMemOperand::MOLoad,
      MFI.getObjectSize(FI), MFI.getObjectAlign(FI));
  BuildMI(MBB, MI, DL, get(Toy::LW), DestReg)
      .addFrameIndex(FI)
      .addImm(0)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}

// "lw rd, 0(%stack.N)" -> returns rd and sets FrameIndex = N.
Register ToyInstrInfo::isLoadFromStackSlot(const MachineInstr &MI,
                                           int &FrameIndex) const {
  if (MI.getOpcode() == Toy::LW && MI.getOperand(1).isFI() &&
      MI.getOperand(2).isImm() && MI.getOperand(2).getImm() == 0) {
    FrameIndex = MI.getOperand(1).getIndex();
    return MI.getOperand(0).getReg();
  }
  return Register();
}

Register ToyInstrInfo::isStoreToStackSlot(const MachineInstr &MI,
                                          int &FrameIndex) const {
  if (MI.getOpcode() == Toy::SW && MI.getOperand(1).isFI() &&
      MI.getOperand(2).isImm() && MI.getOperand(2).getImm() == 0) {
    FrameIndex = MI.getOperand(1).getIndex();
    return MI.getOperand(0).getReg();
  }
  return Register();
}

//===----------------------------------------------------------------------===//
// Branch analysis
//===----------------------------------------------------------------------===//

static bool isCondBranch(unsigned Opc) {
  return Opc == Toy::BNEZ || Opc == Toy::BEQZ;
}

// Describe the terminators of MBB (see TargetInstrInfo.h for the contract):
//   fallthrough only           -> TBB = FBB = null, Cond empty
//   j L                        -> TBB = L, Cond empty
//   bnez r, L                  -> TBB = L, Cond = {BNEZ, r}
//   bnez r, L1 ; j L2          -> TBB = L1, FBB = L2, Cond = {BNEZ, r}
// Returns true if the block cannot be analysed.
bool ToyInstrInfo::analyzeBranch(MachineBasicBlock &MBB,
                                 MachineBasicBlock *&TBB,
                                 MachineBasicBlock *&FBB,
                                 SmallVectorImpl<MachineOperand> &Cond,
                                 bool AllowModify) const {
  TBB = FBB = nullptr;
  Cond.clear();

  MachineBasicBlock::iterator I = MBB.getLastNonDebugInstr();
  if (I == MBB.end() || !isUnpredicatedTerminator(*I))
    return false; // falls through

  // Collect up to two terminators.
  MachineInstr *Last = &*I;
  MachineInstr *SecondLast = nullptr;
  if (I != MBB.begin()) {
    MachineBasicBlock::iterator J = std::prev(I);
    while (J != MBB.begin() && J->isDebugInstr())
      --J;
    if (!J->isDebugInstr() && isUnpredicatedTerminator(*J))
      SecondLast = &*J;
  }

  // Anything other than branches (e.g. RET) or more than two terminators:
  // leave it alone.
  unsigned LastOpc = Last->getOpcode();
  if (LastOpc != Toy::J && !isCondBranch(LastOpc))
    return true;

  if (!SecondLast) {
    if (LastOpc == Toy::J) {
      TBB = Last->getOperand(0).getMBB();
      return false;
    }
    TBB = Last->getOperand(1).getMBB();
    Cond.push_back(MachineOperand::CreateImm(LastOpc));
    Cond.push_back(Last->getOperand(0));
    return false;
  }

  // Make sure there are no more than two terminators.
  if (SecondLast != &*MBB.getFirstTerminator())
    return true;

  unsigned SecondOpc = SecondLast->getOpcode();
  if (isCondBranch(SecondOpc) && LastOpc == Toy::J) {
    TBB = SecondLast->getOperand(1).getMBB();
    Cond.push_back(MachineOperand::CreateImm(SecondOpc));
    Cond.push_back(SecondLast->getOperand(0));
    FBB = Last->getOperand(0).getMBB();
    return false;
  }

  // Two unconditional jumps: the second is dead.
  if (SecondOpc == Toy::J && LastOpc == Toy::J) {
    TBB = SecondLast->getOperand(0).getMBB();
    if (AllowModify)
      Last->eraseFromParent();
    return false;
  }

  return true;
}

unsigned ToyInstrInfo::removeBranch(MachineBasicBlock &MBB,
                                    int *BytesRemoved) const {
  unsigned Count = 0;
  MachineBasicBlock::iterator I = MBB.end();
  while (I != MBB.begin()) {
    --I;
    if (I->isDebugInstr())
      continue;
    unsigned Opc = I->getOpcode();
    if (Opc != Toy::J && !isCondBranch(Opc))
      break;
    I->eraseFromParent();
    I = MBB.end();
    ++Count;
  }
  if (BytesRemoved)
    *BytesRemoved = Count * 4;
  return Count;
}

unsigned ToyInstrInfo::insertBranch(MachineBasicBlock &MBB,
                                    MachineBasicBlock *TBB,
                                    MachineBasicBlock *FBB,
                                    ArrayRef<MachineOperand> Cond,
                                    const DebugLoc &DL,
                                    int *BytesAdded) const {
  assert(TBB && "insertBranch must not be told to insert a fallthrough");
  assert((Cond.size() == 2 || Cond.empty()) && "Toy condition is 2 operands");

  unsigned Count = 0;
  if (Cond.empty()) {
    BuildMI(&MBB, DL, get(Toy::J)).addMBB(TBB);
    Count = 1;
  } else {
    BuildMI(&MBB, DL, get(Cond[0].getImm()))
        .add(Cond[1])
        .addMBB(TBB);
    Count = 1;
    if (FBB) {
      BuildMI(&MBB, DL, get(Toy::J)).addMBB(FBB);
      ++Count;
    }
  }
  if (BytesAdded)
    *BytesAdded = Count * 4;
  return Count;
}

// bnez <-> beqz
bool ToyInstrInfo::reverseBranchCondition(
    SmallVectorImpl<MachineOperand> &Cond) const {
  assert(Cond.size() == 2 && "invalid Toy branch condition");
  Cond[0].setImm(Cond[0].getImm() == Toy::BNEZ ? Toy::BEQZ : Toy::BNEZ);
  return false;
}