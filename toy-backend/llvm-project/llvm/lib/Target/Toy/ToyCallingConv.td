//===-- ToyCallingConv.td - Toy calling convention ---------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 5 (calling convention), from the bring-up wiki's Toy machine:
//
//   arguments : r0-r3, then 4-byte stack slots
//   return    : r0 (and r1 for the high half of an i64)
//   preserved : r8-r11 and lr (callee-saved)
//
// -gen-callingconv emits CC_Toy and RetCC_Toy as C++ functions that
// ToyISelLowering.cpp passes to CCState::AnalyzeFormalArguments,
// AnalyzeCallOperands, AnalyzeReturn and AnalyzeCallResult. CSR_Toy becomes
// CSR_Toy_SaveList / CSR_Toy_RegMask in ToyGenRegisterInfo.inc.
//
//===----------------------------------------------------------------------===//

def CC_Toy : CallingConv<[
  // i1/i8/i16 arguments are promoted to i32 first.
  CCIfType<[i1, i8, i16], CCPromoteToType<i32>>,

  // The first four i32 values go in registers.
  CCIfType<[i32], CCAssignToReg<[R0, R1, R2, R3]>>,

  // The rest go on the stack in 4-byte, 4-aligned slots.
  CCIfType<[i32], CCAssignToStack<4, 4>>
]>;

def RetCC_Toy : CallingConv<[
  CCIfType<[i1, i8, i16], CCPromoteToType<i32>>,
  CCIfType<[i32], CCAssignToReg<[R0, R1]>>
]>;

def CSR_Toy : CalleeSavedRegs<(add LR, R8, R9, R10, R11)>;