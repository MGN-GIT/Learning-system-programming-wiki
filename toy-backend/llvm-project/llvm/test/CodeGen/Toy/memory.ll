; RUN: llc -march=toy -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -march=toy -O0 -verify-machineinstrs < %s -o /dev/null

; Stack locals (frame index elimination), globals (LA) and sub-word access.

@counter = global i32 0

; One 4-byte local: the frame is rounded up to 8 bytes (S64 stack alignment)
; and the frame index becomes an SP-relative offset.
define i32 @local(i32 %a) {
; CHECK-LABEL: local:
; CHECK:       addi sp, sp, -8
; CHECK-NEXT:  sw r0, 4(sp)
; CHECK-NEXT:  lw r0, 4(sp)
; CHECK-NEXT:  addi sp, sp, 8
; CHECK-NEXT:  ret
  %p = alloca i32
  store volatile i32 %a, ptr %p
  %v = load volatile i32, ptr %p
  ret i32 %v
}

define i32 @global_inc() {
; CHECK-LABEL: global_inc:
; CHECK:       la r1, counter
; CHECK-NEXT:  lw r0, 0(r1)
; CHECK-NEXT:  addi r0, r0, 1
; CHECK-NEXT:  sw r0, 0(r1)
; CHECK-NEXT:  ret
  %v = load i32, ptr @counter
  %n = add i32 %v, 1
  store i32 %n, ptr @counter
  ret i32 %n
}

; base + constant folds into the "off(base)" addressing mode.
define i32 @byte_load(ptr %p) {
; CHECK-LABEL: byte_load:
; CHECK:       lb r0, 3(r0)
; CHECK-NEXT:  ret
  %q = getelementptr i8, ptr %p, i32 3
  %b = load i8, ptr %q
  %s = sext i8 %b to i32
  ret i32 %s
}

define void @half_store(ptr %p, i32 %v) {
; CHECK-LABEL: half_store:
; CHECK:       sh r1, 4(r0)
; CHECK-NEXT:  ret
  %t = trunc i32 %v to i16
  %q = getelementptr i16, ptr %p, i32 2
  store i16 %t, ptr %q
  ret void
}

; CHECK-LABEL: counter:
; CHECK-NEXT:  .long 0