//===-- ToyISelDAGToDAG.cpp - Toy instruction selector --------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 6 (instruction selection). Turns the legalized SelectionDAG into Toy
// MachineSDNodes.
//
// Almost everything is done by the generated matcher table
// (ToyGenDAGISel.inc, from the patterns in ToyInstrInfo.td). Hand-written
// code is only needed for:
//   - ISD::FrameIndex used as a value ("address of a local")  -> ADDI fi, 0
//   - the ADDR ComplexPattern (selectAddr) that splits an address into
//     base register / frame index + 16-bit offset for LW/SW/LB/...
// See selectiondag-wiki, "Instruction Selection" and "Matcher Interpreter".
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/ToyMCTargetDesc.h"
#include "Toy.h"
#include "ToyTargetMachine.h"
#include "llvm/CodeGen/SelectionDAGISel.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

#define DEBUG_TYPE "toy-isel"
#define PASS_NAME "Toy DAG->DAG Pattern Instruction Selection"

namespace {

class ToyDAGToDAGISel : public SelectionDAGISel {
public:
  explicit ToyDAGToDAGISel(ToyTargetMachine &TM) : SelectionDAGISel(TM) {}

  void Select(SDNode *N) override;

  // ComplexPattern "ADDR" (ToyInstrInfo.td): Base is a register or a
  // TargetFrameIndex, Offset a 16-bit TargetConstant.
  bool selectAddr(SDValue Addr, SDValue &Base, SDValue &Offset);

// The generated matcher: SelectCode(), CheckComplexPattern(), ...
#include "ToyGenDAGISel.inc"
};

class ToyDAGToDAGISelLegacy : public SelectionDAGISelLegacy {
public:
  static char ID;
  explicit ToyDAGToDAGISelLegacy(ToyTargetMachine &TM)
      : SelectionDAGISelLegacy(ID, std::make_unique<ToyDAGToDAGISel>(TM)) {}
};

} // namespace

char ToyDAGToDAGISelLegacy::ID = 0;

INITIALIZE_PASS(ToyDAGToDAGISelLegacy, DEBUG_TYPE, PASS_NAME, false, false)

FunctionPass *llvm::createToyISelDag(ToyTargetMachine &TM) {
  return new ToyDAGToDAGISelLegacy(TM);
}

void ToyDAGToDAGISel::Select(SDNode *N) {
  if (N->isMachineOpcode()) {
    N->setNodeId(-1);
    return; // already selected
  }

  SDLoc DL(N);
  if (N->getOpcode() == ISD::FrameIndex) {
    // %p = alloca i32  used as a value  ->  addi rd, <fi>, 0
    // eliminateFrameIndex later turns <fi> into sp and fixes the offset.
    int FI = cast<FrameIndexSDNode>(N)->getIndex();
    SDValue TFI = CurDAG->getTargetFrameIndex(FI, MVT::i32);
    SDValue Zero = CurDAG->getTargetConstant(0, DL, MVT::i32);
    CurDAG->SelectNodeTo(N, Toy::ADDI, MVT::i32, TFI, Zero);
    return;
  }

  SelectCode(N);
}

bool ToyDAGToDAGISel::selectAddr(SDValue Addr, SDValue &Base,
                                 SDValue &Offset) {
  SDLoc DL(Addr);

  auto baseOf = [&](SDValue V) {
    if (auto *FIN = dyn_cast<FrameIndexSDNode>(V))
      return CurDAG->getTargetFrameIndex(FIN->getIndex(), MVT::i32);
    return V;
  };

  // base + constant that fits in 16 bits  ->  off(base)
  if (CurDAG->isBaseWithConstantOffset(Addr)) {
    int64_t C = cast<ConstantSDNode>(Addr.getOperand(1))->getSExtValue();
    if (isInt<16>(C)) {
      Base = baseOf(Addr.getOperand(0));
      Offset = CurDAG->getTargetConstant(C, DL, MVT::i32);
      return true;
    }
  }

  // anything else  ->  0(base)
  Base = baseOf(Addr);
  Offset = CurDAG->getTargetConstant(0, DL, MVT::i32);
  return true;
}