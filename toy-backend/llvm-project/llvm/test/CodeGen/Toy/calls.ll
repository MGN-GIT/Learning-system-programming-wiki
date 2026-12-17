; RUN: llc -march=toy -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -march=toy -O0 -verify-machineinstrs < %s -o /dev/null

; Calling convention: r0-r3 then 4-byte stack slots, result in r0,
; lr and r8-r11 callee-saved (saved by PEI only when used).

declare i32 @callee6(i32, i32, i32, i32, i32, i32)
declare i32 @g(i32)

; Arguments 5 and 6 go to 0(sp) and 4(sp) of the reserved call frame.
; %a lives across the call, so it is kept in callee-saved r8.
define i32 @call_stack_args(i32 %a) {
; CHECK-LABEL: call_stack_args:
; CHECK:       addi sp, sp, -16
; CHECK-NEXT:  sw lr, 12(sp)
; CHECK-NEXT:  sw r8, 8(sp)
; CHECK-NEXT:  mv r8, r0
; CHECK-NEXT:  li r0, 6
; CHECK-NEXT:  sw r0, 4(sp)
; CHECK-NEXT:  li r0, 5
; CHECK-NEXT:  sw r0, 0(sp)
; CHECK-NEXT:  mv r0, r8
; CHECK-NEXT:  li r1, 2
; CHECK-NEXT:  li r2, 3
; CHECK-NEXT:  li r3, 4
; CHECK-NEXT:  call callee6
; CHECK-NEXT:  add r0, r0, r8
; CHECK-NEXT:  lw r8, 8(sp)
; CHECK-NEXT:  lw lr, 12(sp)
; CHECK-NEXT:  addi sp, sp, 16
; CHECK-NEXT:  ret
  %r = call i32 @callee6(i32 %a, i32 2, i32 3, i32 4, i32 5, i32 6)
  %s = add i32 %r, %a
  ret i32 %s
}

; The callee side: the 5th and 6th arguments are at 0(sp) and 4(sp).
; A leaf function with no locals has no prologue at all.
define i32 @sixth_arg(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f) {
; CHECK-LABEL: sixth_arg:
; CHECK:       lw r0, 4(sp)
; CHECK-NEXT:  lw r1, 0(sp)
; CHECK-NEXT:  add r0, r1, r0
; CHECK-NEXT:  ret
  %r = add i32 %e, %f
  ret i32 %r
}

; Three values live across calls -> r8, r9, r10 saved and restored.
define i32 @keeps_values(i32 %a, i32 %b) {
; CHECK-LABEL: keeps_values:
; CHECK:       addi sp, sp, -16
; CHECK-NEXT:  sw lr, 12(sp)
; CHECK-NEXT:  sw r8, 8(sp)
; CHECK-NEXT:  sw r9, 4(sp)
; CHECK-NEXT:  sw r10, 0(sp)
; CHECK:       call g
; CHECK:       call g
; CHECK:       lw r10, 0(sp)
; CHECK-NEXT:  lw r9, 4(sp)
; CHECK-NEXT:  lw r8, 8(sp)
; CHECK-NEXT:  lw lr, 12(sp)
; CHECK-NEXT:  addi sp, sp, 16
; CHECK-NEXT:  ret
  %x = call i32 @g(i32 %a)
  %y = call i32 @g(i32 %b)
  %s = add i32 %x, %y
  %t = add i32 %s, %a
  %u = add i32 %t, %b
  ret i32 %u
}