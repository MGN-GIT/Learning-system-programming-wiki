; RUN: llc -march=toy -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -march=toy -O0 -verify-machineinstrs < %s -o /dev/null

; Arithmetic, immediates, constants, shifts, compares and select.

define i32 @add(i32 %a, i32 %b) {
; CHECK-LABEL: add:
; CHECK:       add r0, r0, r1
; CHECK-NEXT:  ret
  %s = add i32 %a, %b
  ret i32 %s
}

define i32 @arith(i32 %a, i32 %b) {
; CHECK-LABEL: arith:
; CHECK:       sub r2, r0, r1
; CHECK-NEXT:  mul r2, r2, r0
; CHECK-NEXT:  div r1, r2, r1
; CHECK-NEXT:  xor r0, r1, r0
; CHECK-NEXT:  ret
  %s = sub i32 %a, %b
  %m = mul i32 %s, %a
  %d = sdiv i32 %m, %b
  %x = xor i32 %d, %a
  ret i32 %x
}

; A 16-bit immediate folds into ADDI.
define i32 @imm(i32 %a) {
; CHECK-LABEL: imm:
; CHECK:       addi r0, r0, 42
; CHECK-NEXT:  ret
  %r = add i32 %a, 42
  ret i32 %r
}

; Anything wider uses LI.
define i32 @bigconst() {
; CHECK-LABEL: bigconst:
; CHECK:       li r0, 305419896
; CHECK-NEXT:  ret
  ret i32 305419896
}

define i32 @shifts(i32 %a, i32 %n) {
; CHECK-LABEL: shifts:
; CHECK:       slli r0, r0, 3
; CHECK-NEXT:  srl r0, r0, r1
; CHECK-NEXT:  ret
  %l = shl i32 %a, 3
  %r = lshr i32 %l, %n
  ret i32 %r
}

define i32 @cmp_slt(i32 %a, i32 %b) {
; CHECK-LABEL: cmp_slt:
; CHECK:       slt r0, r0, r1
; CHECK-NEXT:  ret
  %c = icmp slt i32 %a, %b
  %z = zext i1 %c to i32
  ret i32 %z
}

; a >u b is selected as b <u a (operands swapped).
define i32 @cmp_ugt(i32 %a, i32 %b) {
; CHECK-LABEL: cmp_ugt:
; CHECK:       sltu r0, r1, r0
; CHECK-NEXT:  ret
  %c = icmp ugt i32 %a, %b
  %z = zext i1 %c to i32
  ret i32 %z
}

; No conditional move: select c, a, b == b ^ ((a ^ b) & -c).
define i32 @max(i32 %a, i32 %b) {
; CHECK-LABEL: max:
; CHECK:       slt r2, r1, r0
; CHECK-NEXT:  li r3, 0
; CHECK-NEXT:  sub r2, r3, r2
; CHECK-NEXT:  xor r0, r0, r1
; CHECK-NEXT:  and r0, r0, r2
; CHECK-NEXT:  xor r0, r1, r0
; CHECK-NEXT:  ret
  %c = icmp sgt i32 %a, %b
  %r = select i1 %c, i32 %a, i32 %b
  ret i32 %r
}

; i64 is split into two i32 halves; the carry comes from sltu.
define i64 @add64(i64 %a, i64 %b) {
; CHECK-LABEL: add64:
; CHECK:       add r1, r1, r3
; CHECK-NEXT:  add r2, r0, r2
; CHECK-NEXT:  sltu r0, r2, r0
; CHECK-NEXT:  add r1, r1, r0
; CHECK-NEXT:  mv r0, r2
; CHECK-NEXT:  ret
  %r = add i64 %a, %b
  ret i64 %r
}