//===-- Toy.td - Describe the Toy target machine -----------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 2 of the Toy bring-up: the top-level TableGen file.
//
// llvm-tblgen reads this file (and everything it includes) and generates the
// ToyGen*.inc files listed in CMakeLists.txt:
//   ToyGenRegisterInfo.inc   <- ToyRegisterInfo.td   (-gen-register-info)
//   ToyGenInstrInfo.inc      <- ToyInstrInfo.td      (-gen-instr-info)
//   ToyGenAsmWriter.inc      <- asm strings          (-gen-asm-writer)
//   ToyGenDAGISel.inc        <- Pat<> / patterns     (-gen-dag-isel)
//   ToyGenCallingConv.inc    <- ToyCallingConv.td    (-gen-callingconv)
//   ToyGenSubtargetInfo.inc  <- processors below     (-gen-subtarget)
//   ToyGenSDNodeInfo.inc     <- ToyISD SDNodes       (-gen-sd-node-info)
//
//===----------------------------------------------------------------------===//

include "llvm/Target/Target.td"

include "ToyRegisterInfo.td"
include "ToyCallingConv.td"
include "ToySchedule.td"
include "ToyInstrInfo.td"

// Pointer-typed operands of generic pseudo instructions (e.g. the ones used by
// target-independent code) use the GPR class on Toy.
defm : RemapAllTargetPseudoPointerOperands<GPR>;

def ToyInstrInfo : InstrInfo;

// One processor, "generic", with a trivial scheduling model.
def : ProcessorModel<"generic", ToySchedModel, []>;

def ToyAsmWriter : AsmWriter {
  string AsmWriterClassName = "InstPrinter";
  bit isMCAsmWriter = 1;
}

def Toy : Target {
  let InstructionSet = ToyInstrInfo;
  let AssemblyWriters = [ToyAsmWriter];
}