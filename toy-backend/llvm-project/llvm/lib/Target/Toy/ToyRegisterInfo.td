//===-- ToyRegisterInfo.td - Toy register file -------------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 2 (registers): the Toy machine from the bring-up wiki.
//
//   r0-r15  32-bit general purpose registers
//   sp      stack pointer            (reserved)
//   lr      link register (return address, written by CALL)
//   r11     frame pointer when the function needs one (reserved then)
//
// -gen-register-info turns this into Toy::R0 ... Toy::LR enum values, the
// GPR register class (Toy::GPRRegClass) and the MCRegisterInfo tables.
//
//===----------------------------------------------------------------------===//

class ToyReg<bits<16> Enc, string n> : Register<n> {
  let HWEncoding = Enc;
  let Namespace = "Toy";
}

foreach I = 0-15 in
  def R#I : ToyReg<I, "r"#I>, DwarfRegNum<[I]>;

def SP : ToyReg<16, "sp">, DwarfRegNum<[16]>;
def LR : ToyReg<17, "lr">, DwarfRegNum<[17]>;

// Allocation order: caller-saved first (r0-r7, r12-r15), then callee-saved
// (r8-r11) and lr. SP is in the class so it can be used as a base register in
// loads and stores, but it is reserved in ToyRegisterInfo::getReservedRegs.
def GPR : RegisterClass<"Toy", [i32], 32,
                        (add (sequence "R%u", 0, 7),
                             (sequence "R%u", 12, 15),
                             (sequence "R%u", 8, 11),
                             LR, SP)>;