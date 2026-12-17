//===-- ToyInstrInfo.td - Toy instructions -----------------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 6 (instructions and selection patterns).
//
// Every `def` below becomes a Toy::<NAME> opcode (-gen-instr-info), an entry
// in the asm writer (-gen-asm-writer) and, if it has a pattern, a rule in the
// DAG matcher table (-gen-dag-isel). See selectiondag-wiki, "Pattern Language".
//
// Toy has no instruction encodings: it prints assembly only (no .o output),
// so no Inst{} bit fields are needed.
//
//===----------------------------------------------------------------------===//

//===----------------------------------------------------------------------===//
// Toy-specific SelectionDAG nodes (ToyISD::*), created in ToyISelLowering.cpp.
// -gen-sd-node-info turns these into the ToyISD enum and the node table.
//===----------------------------------------------------------------------===//

def SDT_ToyCall      : SDTypeProfile<0, -1, [SDTCisVT<0, i32>]>;
def SDT_ToyWrapper   : SDTypeProfile<1, 1, [SDTCisSameAs<0, 1>,
                                            SDTCisPtrTy<0>]>;
def SDT_ToyCallSeqStart : SDCallSeqStart<[SDTCisVT<0, i32>,
                                          SDTCisVT<1, i32>]>;
def SDT_ToyCallSeqEnd   : SDCallSeqEnd<[SDTCisVT<0, i32>,
                                        SDTCisVT<1, i32>]>;

// Function call: operand 0 is the callee, then argument registers and the
// register mask (variadic).
def ToyCall : SDNode<"ToyISD::CALL", SDT_ToyCall,
                     [SDNPHasChain, SDNPOptInGlue, SDNPOutGlue,
                      SDNPVariadic]>;

// Return: the variadic operands are the registers holding the return value.
def ToyRet : SDNode<"ToyISD::RET_GLUE", SDTNone,
                    [SDNPHasChain, SDNPOptInGlue, SDNPVariadic]>;

// Wraps a TargetGlobalAddress / TargetExternalSymbol so it can be selected
// into LA (load address).
def ToyWrapper : SDNode<"ToyISD::WRAPPER", SDT_ToyWrapper>;

def ToyCallSeqStart : SDNode<"ISD::CALLSEQ_START", SDT_ToyCallSeqStart,
                             [SDNPHasChain, SDNPOutGlue]>;
def ToyCallSeqEnd   : SDNode<"ISD::CALLSEQ_END", SDT_ToyCallSeqEnd,
                             [SDNPHasChain, SDNPOptInGlue, SDNPOutGlue]>;

//===----------------------------------------------------------------------===//
// Operands
//===----------------------------------------------------------------------===//

// 16-bit signed immediate (ADDI, ANDI, ORI, XORI, load/store offsets).
def simm16 : Operand<i32>, ImmLeaf<i32, [{ return isInt<16>(Imm); }]>;

// 5-bit shift amount.
def uimm5 : Operand<i32>, ImmLeaf<i32, [{ return isUInt<5>(Imm); }]>;

// Memory operand "offset(base)". Two MachineOperands: base register (or a
// frame index before PEI) and a 16-bit offset. Printed by printMemOperand.
def memop : Operand<i32> {
  let PrintMethod = "printMemOperand";
  let MIOperandInfo = (ops GPR, i32imm);
}

// Address selection: ToyDAGToDAGISel::selectAddr splits an address into
// base + offset (handles frame indices and reg+const).
def ADDR : ComplexPattern<i32, 2, "selectAddr", [frameindex], []>;

def toybrtarget   : Operand<OtherVT>;  // basic block label
def toycalltarget : Operand<i32>;      // function symbol
def toysym        : Operand<i32>;      // any global symbol (for LA)

//===----------------------------------------------------------------------===//
// Instruction classes
//===----------------------------------------------------------------------===//

class ToyInst<dag outs, dag ins, string asmstr, list<dag> pattern>
    : Instruction {
  let Namespace = "Toy";
  let OutOperandList = outs;
  let InOperandList = ins;
  let AsmString = asmstr;
  let Pattern = pattern;
  let Size = 4;
}

// Instructions that exist only inside the compiler.
class ToyPseudo<dag outs, dag ins, string asmstr, list<dag> pattern>
    : ToyInst<outs, ins, asmstr, pattern> {
  let isPseudo = 1;
  let isCodeGenOnly = 1;
}

// rd = rs1 op rs2
class ALU_rr<string opstr, SDNode OpNode, bit comm = 0>
    : ToyInst<(outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2),
              !strconcat(opstr, "\t$rd, $rs1, $rs2"),
              [(set GPR:$rd, (OpNode GPR:$rs1, GPR:$rs2))]> {
  let isCommutable = comm;
}

// rd = rs1 op imm
class ALU_ri<string opstr, SDNode OpNode, Operand immop>
    : ToyInst<(outs GPR:$rd), (ins GPR:$rs1, immop:$imm),
              !strconcat(opstr, "\t$rd, $rs1, $imm"),
              [(set GPR:$rd, (OpNode GPR:$rs1, immop:$imm))]>;

// rd = (rs1 cc rs2) ? 1 : 0
class SetCC_rr<string opstr, CondCode cc>
    : ToyInst<(outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2),
              !strconcat(opstr, "\t$rd, $rs1, $rs2"),
              [(set GPR:$rd, (setcc GPR:$rs1, GPR:$rs2, cc))]>;

//===----------------------------------------------------------------------===//
// Arithmetic and logic
//===----------------------------------------------------------------------===//

def ADD  : ALU_rr<"add",  add, 1>;
def SUB  : ALU_rr<"sub",  sub>;
def MUL  : ALU_rr<"mul",  mul, 1>;
def DIV  : ALU_rr<"div",  sdiv>;
def DIVU : ALU_rr<"divu", udiv>;
def REM  : ALU_rr<"rem",  srem>;
def REMU : ALU_rr<"remu", urem>;
def AND  : ALU_rr<"and",  and, 1>;
def OR   : ALU_rr<"or",   or,  1>;
def XOR  : ALU_rr<"xor",  xor, 1>;
def SLL  : ALU_rr<"sll",  shl>;
def SRL  : ALU_rr<"srl",  srl>;
def SRA  : ALU_rr<"sra",  sra>;

def ADDI : ALU_ri<"addi", add, simm16>;
def ANDI : ALU_ri<"andi", and, simm16>;
def ORI  : ALU_ri<"ori",  or,  simm16>;
def XORI : ALU_ri<"xori", xor, simm16>;
def SLLI : ALU_ri<"slli", shl, uimm5>;
def SRLI : ALU_ri<"srli", srl, uimm5>;
def SRAI : ALU_ri<"srai", sra, uimm5>;

// Register copy, used by ToyInstrInfo::copyPhysReg.
let isMoveReg = 1, hasSideEffects = 0, mayLoad = 0, mayStore = 0 in
def MV : ToyInst<(outs GPR:$rd), (ins GPR:$rs), "mv\t$rd, $rs", []>;

// Load a full 32-bit immediate (Toy is a teaching machine, so it has one).
let isReMaterializable = 1, isAsCheapAsAMove = 1 in
def LI : ToyInst<(outs GPR:$rd), (ins i32imm:$imm), "li\t$rd, $imm",
                 [(set GPR:$rd, imm:$imm)]>;

// Load the address of a global symbol.
let isReMaterializable = 1 in
def LA : ToyInst<(outs GPR:$rd), (ins toysym:$sym), "la\t$rd, $sym", []>;
def : Pat<(ToyWrapper tglobaladdr:$g),   (LA tglobaladdr:$g)>;
def : Pat<(ToyWrapper texternalsym:$s),  (LA texternalsym:$s)>;

//===----------------------------------------------------------------------===//
// Comparisons (result is 0 or 1; see setBooleanContents in ISelLowering)
//===----------------------------------------------------------------------===//

def SEQ  : SetCC_rr<"seq",  SETEQ>;
def SNE  : SetCC_rr<"sne",  SETNE>;
def SLT  : SetCC_rr<"slt",  SETLT>;
def SLE  : SetCC_rr<"sle",  SETLE>;
def SLTU : SetCC_rr<"sltu", SETULT>;
def SLEU : SetCC_rr<"sleu", SETULE>;

// a > b  is  b < a, and so on: swap the operands.
def : Pat<(setcc GPR:$a, GPR:$b, SETGT),  (SLT  GPR:$b, GPR:$a)>;
def : Pat<(setcc GPR:$a, GPR:$b, SETGE),  (SLE  GPR:$b, GPR:$a)>;
def : Pat<(setcc GPR:$a, GPR:$b, SETUGT), (SLTU GPR:$b, GPR:$a)>;
def : Pat<(setcc GPR:$a, GPR:$b, SETUGE), (SLEU GPR:$b, GPR:$a)>;

// select c, a, b  (c is 0 or 1)  ==>  b ^ ((a ^ b) & -c)
// Toy has no conditional move, so select is open-coded with four ALU ops.
def : Pat<(select GPR:$c, GPR:$a, GPR:$b),
          (XOR GPR:$b, (AND (XOR GPR:$a, GPR:$b), (SUB (LI 0), GPR:$c)))>;

//===----------------------------------------------------------------------===//
// Loads and stores:  lw rd, off(base)   sw rs, off(base)
//===----------------------------------------------------------------------===//

let mayLoad = 1, hasSideEffects = 0 in {
  def LW  : ToyInst<(outs GPR:$rd), (ins memop:$addr), "lw\t$rd, $addr",
                    [(set GPR:$rd, (load ADDR:$addr))]>;
  def LH  : ToyInst<(outs GPR:$rd), (ins memop:$addr), "lh\t$rd, $addr",
                    [(set GPR:$rd, (sextloadi16 ADDR:$addr))]>;
  def LHU : ToyInst<(outs GPR:$rd), (ins memop:$addr), "lhu\t$rd, $addr",
                    [(set GPR:$rd, (zextloadi16 ADDR:$addr))]>;
  def LB  : ToyInst<(outs GPR:$rd), (ins memop:$addr), "lb\t$rd, $addr",
                    [(set GPR:$rd, (sextloadi8 ADDR:$addr))]>;
  def LBU : ToyInst<(outs GPR:$rd), (ins memop:$addr), "lbu\t$rd, $addr",
                    [(set GPR:$rd, (zextloadi8 ADDR:$addr))]>;
}
def : Pat<(extloadi16 ADDR:$addr), (LHU ADDR:$addr)>;
def : Pat<(extloadi8  ADDR:$addr), (LBU ADDR:$addr)>;

let mayStore = 1, hasSideEffects = 0 in {
  def SW : ToyInst<(outs), (ins GPR:$rs, memop:$addr), "sw\t$rs, $addr",
                   [(store GPR:$rs, ADDR:$addr)]>;
  def SH : ToyInst<(outs), (ins GPR:$rs, memop:$addr), "sh\t$rs, $addr",
                   [(truncstorei16 GPR:$rs, ADDR:$addr)]>;
  def SB : ToyInst<(outs), (ins GPR:$rs, memop:$addr), "sb\t$rs, $addr",
                   [(truncstorei8 GPR:$rs, ADDR:$addr)]>;
}

//===----------------------------------------------------------------------===//
// Branches
//===----------------------------------------------------------------------===//

let isBranch = 1, isTerminator = 1, hasSideEffects = 0 in {
  def BNEZ : ToyInst<(outs), (ins GPR:$rs, toybrtarget:$dst),
                     "bnez\t$rs, $dst", [(brcond GPR:$rs, bb:$dst)]>;
  def BEQZ : ToyInst<(outs), (ins GPR:$rs, toybrtarget:$dst),
                     "beqz\t$rs, $dst", []>;
  let isBarrier = 1 in
  def J : ToyInst<(outs), (ins toybrtarget:$dst), "j\t$dst", [(br bb:$dst)]>;
}

// Fold an explicit compare-with-zero into the branch.
def : Pat<(brcond (i32 (setne GPR:$rs, 0)), bb:$dst), (BNEZ GPR:$rs, bb:$dst)>;
def : Pat<(brcond (i32 (seteq GPR:$rs, 0)), bb:$dst), (BEQZ GPR:$rs, bb:$dst)>;

//===----------------------------------------------------------------------===//
// Calls and return
//===----------------------------------------------------------------------===//

// CALL writes the return address to LR. Which other registers are clobbered
// is described by the register-mask operand that LowerCall adds.
let isCall = 1, Defs = [LR], Uses = [SP] in {
  def CALL  : ToyInst<(outs), (ins toycalltarget:$func), "call\t$func", []>;
  def CALLR : ToyInst<(outs), (ins GPR:$rs), "callr\t$rs", [(ToyCall GPR:$rs)]>;
}
def : Pat<(ToyCall tglobaladdr:$f),  (CALL tglobaladdr:$f)>;
def : Pat<(ToyCall texternalsym:$f), (CALL texternalsym:$f)>;

let isReturn = 1, isTerminator = 1, isBarrier = 1, Uses = [LR],
    hasSideEffects = 0 in
def RET : ToyInst<(outs), (ins), "ret", [(ToyRet)]>;

// Call-frame setup/teardown. They become nothing: Toy reserves the outgoing
// argument area in the prologue (see ToyFrameLowering).
let Defs = [SP], Uses = [SP] in {
  def ADJCALLSTACKDOWN : ToyPseudo<(outs), (ins i32imm:$amt1, i32imm:$amt2),
                                   "#ADJCALLSTACKDOWN $amt1 $amt2",
                                   [(ToyCallSeqStart timm:$amt1, timm:$amt2)]>;
  def ADJCALLSTACKUP   : ToyPseudo<(outs), (ins i32imm:$amt1, i32imm:$amt2),
                                   "#ADJCALLSTACKUP $amt1 $amt2",
                                   [(ToyCallSeqEnd timm:$amt1, timm:$amt2)]>;
}