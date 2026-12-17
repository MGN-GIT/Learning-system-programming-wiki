//===-- ToyISelLowering.cpp - Toy DAG lowering ----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 5 (TargetLowering) and STEP 8 (calls).
//
// SelectionDAGBuilder turns LLVM IR into a target-independent DAG, but it asks
// this class for everything that depends on the ABI:
//
//   define i32 @f(i32 %a, i32 %b)   -> LowerFormalArguments: CopyFromReg r0/r1
//   call i32 @g(i32 %x)             -> LowerCall:  CALLSEQ_START, CopyToReg r0,
//                                      ToyISD::CALL, CALLSEQ_END, CopyFromReg r0
//   ret i32 %v                      -> LowerReturn: CopyToReg r0, ToyISD::RET_GLUE
//   @global                         -> LowerOperation: ToyISD::WRAPPER (-> LA)
//
// The constructor tells the legalizer which operations Toy cannot do, so it
// rewrites them (Expand) into ones that it can.
//
//===----------------------------------------------------------------------===//

#include "ToyISelLowering.h"
#include "MCTargetDesc/ToyMCTargetDesc.h"
#include "ToySubtarget.h"
#include "llvm/CodeGen/CallingConvLower.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/SelectionDAGNodes.h"
#include "llvm/IR/Function.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

#define DEBUG_TYPE "toy-lower"

// CC_Toy and RetCC_Toy, generated from ToyCallingConv.td.
#define GET_CALLING_CONV_IMPL
#include "ToyGenCallingConv.inc"

ToyTargetLowering::ToyTargetLowering(const TargetMachine &TM,
                                     const ToySubtarget &STI)
    : TargetLowering(TM, STI), STI(STI) {
  // i32 is the only legal type; it lives in GPR. Everything narrower is
  // promoted to i32, everything wider is split into i32 halves.
  addRegisterClass(MVT::i32, &Toy::GPRRegClass);
  computeRegisterProperties(STI.getRegisterInfo());

  setStackPointerRegisterToSaveRestore(Toy::SP);

  // SEQ/SLT/... produce exactly 0 or 1.
  setBooleanContents(ZeroOrOneBooleanContent);

  // Addresses of globals need a Toy node (WRAPPER -> LA).
  setOperationAction(ISD::GlobalAddress, MVT::i32, Custom);
  setOperationAction(ISD::ExternalSymbol, MVT::i32, Custom);

  // Branches: Toy only has "branch if register is (non)zero", so a fused
  // compare-and-branch (BR_CC) becomes setcc + brcond.
  setOperationAction(ISD::BR_CC, MVT::i32, Expand);
  setOperationAction(ISD::BR_JT, MVT::Other, Expand);
  setOperationAction(ISD::BRIND, MVT::Other, Expand);
  setOperationAction(ISD::SELECT_CC, MVT::i32, Expand);
  setMinimumJumpTableEntries(UINT_MAX); // never build jump tables

  // No instructions for these; the legalizer open-codes them.
  for (unsigned Op :
       {ISD::SDIVREM, ISD::UDIVREM, ISD::SMUL_LOHI, ISD::UMUL_LOHI,
        ISD::MULHS, ISD::MULHU, ISD::ROTL, ISD::ROTR, ISD::BSWAP, ISD::CTPOP,
        ISD::CTLZ, ISD::CTTZ, ISD::SHL_PARTS, ISD::SRA_PARTS, ISD::SRL_PARTS,
        ISD::UADDO, ISD::USUBO, ISD::SADDO, ISD::SSUBO, ISD::UADDO_CARRY,
        ISD::USUBO_CARRY, ISD::DYNAMIC_STACKALLOC, ISD::STACKSAVE,
        ISD::STACKRESTORE})
    setOperationAction(Op, MVT::i32, Expand);

  // sext_inreg (e.g. "trunc to i8 then sext") becomes shl + sra.
  for (MVT VT : {MVT::i1, MVT::i8, MVT::i16})
    setOperationAction(ISD::SIGN_EXTEND_INREG, VT, Expand);

  // There is no 1-bit load: load a byte instead.
  for (unsigned Ext : {ISD::EXTLOAD, ISD::ZEXTLOAD, ISD::SEXTLOAD})
    setLoadExtAction(Ext, MVT::i32, MVT::i1, Promote);

  setMinFunctionAlignment(Align(4));
}

//===----------------------------------------------------------------------===//
// Custom lowering
//===----------------------------------------------------------------------===//

SDValue ToyTargetLowering::LowerOperation(SDValue Op, SelectionDAG &DAG) const {
  switch (Op.getOpcode()) {
  case ISD::GlobalAddress:
    return lowerGlobalAddress(Op, DAG);
  case ISD::ExternalSymbol:
    return lowerExternalSymbol(Op, DAG);
  default:
    llvm_unreachable("Toy: unexpected operation marked Custom");
  }
}

// (GlobalAddress @g+off)  ->  (ToyISD::WRAPPER (TargetGlobalAddress @g+off))
// which ToyInstrInfo.td selects as "la rd, g+off".
SDValue ToyTargetLowering::lowerGlobalAddress(SDValue Op,
                                              SelectionDAG &DAG) const {
  SDLoc DL(Op);
  const auto *GA = cast<GlobalAddressSDNode>(Op);
  SDValue Target = DAG.getTargetGlobalAddress(GA->getGlobal(), DL, MVT::i32,
                                              GA->getOffset());
  return DAG.getNode(ToyISD::WRAPPER, DL, MVT::i32, Target);
}

SDValue ToyTargetLowering::lowerExternalSymbol(SDValue Op,
                                               SelectionDAG &DAG) const {
  SDLoc DL(Op);
  const auto *ES = cast<ExternalSymbolSDNode>(Op);
  SDValue Target = DAG.getTargetExternalSymbol(ES->getSymbol(), MVT::i32);
  return DAG.getNode(ToyISD::WRAPPER, DL, MVT::i32, Target);
}

//===----------------------------------------------------------------------===//
// Calling convention helpers
//===----------------------------------------------------------------------===//

// A small value (i8, i16, i1) assigned to a 32-bit location must be widened
// the way the calling convention says.
static SDValue extendToLoc(SDValue Val, const CCValAssign &VA,
                           SelectionDAG &DAG, const SDLoc &DL) {
  switch (VA.getLocInfo()) {
  case CCValAssign::Full:
    return Val;
  case CCValAssign::SExt:
    return DAG.getNode(ISD::SIGN_EXTEND, DL, VA.getLocVT(), Val);
  case CCValAssign::ZExt:
    return DAG.getNode(ISD::ZERO_EXTEND, DL, VA.getLocVT(), Val);
  case CCValAssign::AExt:
    return DAG.getNode(ISD::ANY_EXTEND, DL, VA.getLocVT(), Val);
  default:
    llvm_unreachable("Toy: unexpected CCValAssign::LocInfo");
  }
}

// The reverse: a 32-bit location that holds a narrower value.
static SDValue truncateFromLoc(SDValue Val, const CCValAssign &VA,
                               SelectionDAG &DAG, const SDLoc &DL) {
  switch (VA.getLocInfo()) {
  case CCValAssign::Full:
    return Val;
  case CCValAssign::SExt:
    Val = DAG.getNode(ISD::AssertSext, DL, VA.getLocVT(), Val,
                      DAG.getValueType(VA.getValVT()));
    break;
  case CCValAssign::ZExt:
    Val = DAG.getNode(ISD::AssertZext, DL, VA.getLocVT(), Val,
                      DAG.getValueType(VA.getValVT()));
    break;
  case CCValAssign::AExt:
    break;
  default:
    llvm_unreachable("Toy: unexpected CCValAssign::LocInfo");
  }
  return DAG.getNode(ISD::TRUNCATE, DL, VA.getValVT(), Val);
}

//===----------------------------------------------------------------------===//
// Incoming arguments
//===----------------------------------------------------------------------===//

SDValue ToyTargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CallConv, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  if (IsVarArg)
    report_fatal_error("Toy: variadic functions are not supported");

  MachineFunction &MF = DAG.getMachineFunction();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  MachineRegisterInfo &MRI = MF.getRegInfo();

  // Ask CC_Toy where each argument lives.
  SmallVector<CCValAssign, 16> ArgLocs;
  CCState CCInfo(CallConv, IsVarArg, MF, ArgLocs, *DAG.getContext());
  CCInfo.AnalyzeFormalArguments(Ins, CC_Toy);

  for (const CCValAssign &VA : ArgLocs) {
    SDValue ArgValue;
    if (VA.isRegLoc()) {
      // r0-r3: the physical register is live into the function; copy it into
      // a virtual register so the allocator is free to move it.
      Register VReg = MRI.createVirtualRegister(&Toy::GPRRegClass);
      MRI.addLiveIn(VA.getLocReg(), VReg);
      ArgValue = DAG.getCopyFromReg(Chain, DL, VReg, VA.getLocVT());
    } else {
      // Stack argument: a fixed object at a non-negative offset from the
      // incoming SP (the caller's outgoing-argument area).
      assert(VA.isMemLoc());
      int FI = MFI.CreateFixedObject(4, VA.getLocMemOffset(),
                                     /*IsImmutable=*/true);
      SDValue FIN = DAG.getFrameIndex(FI, MVT::i32);
      ArgValue = DAG.getLoad(VA.getLocVT(), DL, Chain, FIN,
                             MachinePointerInfo::getFixedStack(MF, FI));
    }
    InVals.push_back(truncateFromLoc(ArgValue, VA, DAG, DL));
  }
  return Chain;
}

//===----------------------------------------------------------------------===//
// Calls
//===----------------------------------------------------------------------===//

SDValue ToyTargetLowering::LowerCall(TargetLowering::CallLoweringInfo &CLI,
                                     SmallVectorImpl<SDValue> &InVals) const {
  SelectionDAG &DAG = CLI.DAG;
  SDLoc &DL = CLI.DL;
  SmallVectorImpl<ISD::OutputArg> &Outs = CLI.Outs;
  SmallVectorImpl<SDValue> &OutVals = CLI.OutVals;
  SmallVectorImpl<ISD::InputArg> &Ins = CLI.Ins;
  SDValue Chain = CLI.Chain;
  SDValue Callee = CLI.Callee;
  CallingConv::ID CallConv = CLI.CallConv;
  bool IsVarArg = CLI.IsVarArg;

  CLI.IsTailCall = false; // Toy does not implement tail calls
  if (IsVarArg)
    report_fatal_error("Toy: calls to variadic functions are not supported");

  MachineFunction &MF = DAG.getMachineFunction();

  // 1. Where does each outgoing argument go?
  SmallVector<CCValAssign, 16> ArgLocs;
  CCState CCInfo(CallConv, IsVarArg, MF, ArgLocs, *DAG.getContext());
  CCInfo.AnalyzeCallOperands(Outs, CC_Toy);
  unsigned NumBytes = CCInfo.getStackSize();

  // 2. Open the call sequence (ADJCALLSTACKDOWN).
  Chain = DAG.getCALLSEQ_START(Chain, NumBytes, 0, DL);

  // 3. Registers and stack stores for the arguments.
  SmallVector<std::pair<Register, SDValue>, 4> RegsToPass;
  SmallVector<SDValue, 8> MemOpChains;
  SDValue StackPtr;
  for (unsigned I = 0, E = ArgLocs.size(); I != E; ++I) {
    const CCValAssign &VA = ArgLocs[I];
    SDValue Arg = extendToLoc(OutVals[I], VA, DAG, DL);
    if (VA.isRegLoc()) {
      RegsToPass.push_back({VA.getLocReg(), Arg});
      continue;
    }
    // Stack arguments go at SP + offset (the reserved outgoing area).
    if (!StackPtr)
      StackPtr = DAG.getCopyFromReg(Chain, DL, Toy::SP, MVT::i32);
    SDValue Addr = DAG.getNode(ISD::ADD, DL, MVT::i32, StackPtr,
                               DAG.getIntPtrConstant(VA.getLocMemOffset(), DL));
    MemOpChains.push_back(DAG.getStore(Chain, DL, Arg, Addr,
                                       MachinePointerInfo()));
  }
  if (!MemOpChains.empty())
    Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, MemOpChains);

  // Copies into r0-r3 are glued together and to the call so nothing can be
  // scheduled between them and clobber an argument register.
  SDValue Glue;
  for (auto &[Reg, Val] : RegsToPass) {
    Chain = DAG.getCopyToReg(Chain, DL, Reg, Val, Glue);
    Glue = Chain.getValue(1);
  }

  // 4. The callee: a direct call uses a target symbol (selected as CALL);
  //    anything else stays in a register (selected as CALLR).
  if (auto *G = dyn_cast<GlobalAddressSDNode>(Callee))
    Callee = DAG.getTargetGlobalAddress(G->getGlobal(), DL, MVT::i32,
                                        G->getOffset());
  else if (auto *ES = dyn_cast<ExternalSymbolSDNode>(Callee))
    Callee = DAG.getTargetExternalSymbol(ES->getSymbol(), MVT::i32);

  // 5. The CALL node: callee, argument registers (so they stay live), the
  //    register mask (which registers survive the call), and the glue.
  SmallVector<SDValue, 8> Ops;
  Ops.push_back(Chain);
  Ops.push_back(Callee);
  for (auto &[Reg, Val] : RegsToPass)
    Ops.push_back(DAG.getRegister(Reg, Val.getValueType()));
  const TargetRegisterInfo *TRI = STI.getRegisterInfo();
  Ops.push_back(DAG.getRegisterMask(TRI->getCallPreservedMask(MF, CallConv)));
  if (Glue.getNode())
    Ops.push_back(Glue);

  Chain = DAG.getNode(ToyISD::CALL, DL, DAG.getVTList(MVT::Other, MVT::Glue),
                      Ops);
  Glue = Chain.getValue(1);

  // 6. Close the call sequence (ADJCALLSTACKUP) and read the results.
  Chain = DAG.getCALLSEQ_END(Chain, NumBytes, 0, Glue, DL);
  Glue = Chain.getValue(1);

  return lowerCallResult(Chain, Glue, CallConv, IsVarArg, Ins, DL, DAG, InVals);
}

SDValue ToyTargetLowering::lowerCallResult(
    SDValue Chain, SDValue InGlue, CallingConv::ID CallConv, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  SmallVector<CCValAssign, 4> RVLocs;
  CCState CCInfo(CallConv, IsVarArg, DAG.getMachineFunction(), RVLocs,
                 *DAG.getContext());
  CCInfo.AnalyzeCallResult(Ins, RetCC_Toy);

  for (const CCValAssign &VA : RVLocs) {
    SDValue Val =
        DAG.getCopyFromReg(Chain, DL, VA.getLocReg(), VA.getLocVT(), InGlue);
    Chain = Val.getValue(1);
    InGlue = Val.getValue(2);
    InVals.push_back(truncateFromLoc(Val, VA, DAG, DL));
  }
  return Chain;
}

//===----------------------------------------------------------------------===//
// Return
//===----------------------------------------------------------------------===//

// Values that do not fit in r0/r1 (e.g. i128) are returned through memory
// instead (sret demotion, done by the generic code when this returns false).
bool ToyTargetLowering::CanLowerReturn(
    CallingConv::ID CallConv, MachineFunction &MF, bool IsVarArg,
    const SmallVectorImpl<ISD::OutputArg> &Outs, LLVMContext &Context,
    const Type * /*RetTy*/) const {
  SmallVector<CCValAssign, 4> RVLocs;
  CCState CCInfo(CallConv, IsVarArg, MF, RVLocs, Context);
  return CCInfo.CheckReturn(Outs, RetCC_Toy);
}

SDValue
ToyTargetLowering::LowerReturn(SDValue Chain, CallingConv::ID CallConv,
                               bool IsVarArg,
                               const SmallVectorImpl<ISD::OutputArg> &Outs,
                               const SmallVectorImpl<SDValue> &OutVals,
                               const SDLoc &DL, SelectionDAG &DAG) const {
  SmallVector<CCValAssign, 4> RVLocs;
  CCState CCInfo(CallConv, IsVarArg, DAG.getMachineFunction(), RVLocs,
                 *DAG.getContext());
  CCInfo.AnalyzeReturn(Outs, RetCC_Toy);

  SDValue Glue;
  SmallVector<SDValue, 4> RetOps(1, Chain);
  for (unsigned I = 0, E = RVLocs.size(); I != E; ++I) {
    const CCValAssign &VA = RVLocs[I];
    SDValue Val = extendToLoc(OutVals[I], VA, DAG, DL);
    Chain = DAG.getCopyToReg(Chain, DL, VA.getLocReg(), Val, Glue);
    Glue = Chain.getValue(1);
    // Listing the register keeps the copy alive until the RET.
    RetOps.push_back(DAG.getRegister(VA.getLocReg(), VA.getLocVT()));
  }
  RetOps[0] = Chain;
  if (Glue.getNode())
    RetOps.push_back(Glue);

  return DAG.getNode(ToyISD::RET_GLUE, DL, MVT::Other, RetOps);
}