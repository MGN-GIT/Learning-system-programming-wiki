; RUN: llc -march=toy -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -march=toy -O0 -verify-machineinstrs < %s -o /dev/null

; Branches (BR_CC is expanded to setcc + bnez) and a loop with PHIs.
; At -O2 these also exercise analyzeBranch / insertBranch / removeBranch.

define i32 @branch(i32 %a, i32 %b) {
; CHECK-LABEL: branch:
; CHECK:       sne r2, r0, r1
; CHECK-NEXT:  bnez r2, .LBB0_2
; CHECK-NEXT:  # %bb.1:
; CHECK-NEXT:  li r0, 1
; CHECK-NEXT:  ret
; CHECK-NEXT:  .LBB0_2:
; CHECK-NEXT:  sub r0, r0, r1
; CHECK-NEXT:  ret
entry:
  %c = icmp eq i32 %a, %b
  br i1 %c, label %then, label %else
then:
  ret i32 1
else:
  %d = sub i32 %a, %b
  ret i32 %d
}

define i32 @sum_to(i32 %n) {
; CHECK-LABEL: sum_to:
; CHECK:       mv r1, r0
; CHECK-NEXT:  li r0, 0
; CHECK-NEXT:  li r2, 0
; CHECK-NEXT:  .LBB1_1:
; CHECK:       add r0, r0, r2
; CHECK-NEXT:  addi r2, r2, 1
; CHECK-NEXT:  slt r3, r2, r1
; CHECK-NEXT:  bnez r3, .LBB1_1
; CHECK-NEXT:  # %bb.2:
; CHECK-NEXT:  ret
entry:
  br label %loop
loop:
  %i = phi i32 [ 0, %entry ], [ %i.next, %loop ]
  %acc = phi i32 [ 0, %entry ], [ %acc.next, %loop ]
  %acc.next = add i32 %acc, %i
  %i.next = add i32 %i, 1
  %done = icmp sge i32 %i.next, %n
  br i1 %done, label %exit, label %loop
exit:
  ret i32 %acc.next
}