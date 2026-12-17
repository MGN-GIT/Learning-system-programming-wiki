; Exercises every part of the Toy backend.

@counter = global i32 0
@bytes = global [4 x i8] zeroinitializer

define i32 @arith(i32 %a, i32 %b) {
  %s = sub i32 %a, %b
  %m = mul i32 %s, %a
  %d = sdiv i32 %m, %b
  %x = xor i32 %d, %a
  ret i32 %x
}

define i32 @imm(i32 %a) {
  %r = add i32 %a, 42
  ret i32 %r
}

define i32 @bigconst() {
  ret i32 305419896
}

define i32 @shifts(i32 %a, i32 %n) {
  %l = shl i32 %a, 3
  %r = lshr i32 %l, %n
  ret i32 %r
}

define i32 @cmp_slt(i32 %a, i32 %b) {
  %c = icmp slt i32 %a, %b
  %z = zext i1 %c to i32
  ret i32 %z
}

define i32 @cmp_ugt(i32 %a, i32 %b) {
  %c = icmp ugt i32 %a, %b
  %z = zext i1 %c to i32
  ret i32 %z
}

define i32 @max(i32 %a, i32 %b) {
  %c = icmp sgt i32 %a, %b
  %r = select i1 %c, i32 %a, i32 %b
  ret i32 %r
}

define i32 @local(i32 %a) {
  %p = alloca i32
  store volatile i32 %a, ptr %p
  %v = load volatile i32, ptr %p
  ret i32 %v
}

define i32 @global_inc() {
  %v = load i32, ptr @counter
  %n = add i32 %v, 1
  store i32 %n, ptr @counter
  ret i32 %n
}

define i32 @byte_load(ptr %p) {
  %q = getelementptr i8, ptr %p, i32 3
  %b = load i8, ptr %q
  %s = sext i8 %b to i32
  ret i32 %s
}

define void @half_store(ptr %p, i32 %v) {
  %t = trunc i32 %v to i16
  %q = getelementptr i16, ptr %p, i32 2
  store i16 %t, ptr %q
  ret void
}

define i32 @branch(i32 %a, i32 %b) {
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

declare i32 @callee6(i32, i32, i32, i32, i32, i32)

define i32 @call_stack_args(i32 %a) {
  %r = call i32 @callee6(i32 %a, i32 2, i32 3, i32 4, i32 5, i32 6)
  %s = add i32 %r, %a
  ret i32 %s
}

define i32 @sixth_arg(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f) {
  %r = add i32 %e, %f
  ret i32 %r
}

declare i32 @g(i32)

define i32 @keeps_values(i32 %a, i32 %b) {
  %x = call i32 @g(i32 %a)
  %y = call i32 @g(i32 %b)
  %s = add i32 %x, %y
  %t = add i32 %s, %a
  %u = add i32 %t, %b
  ret i32 %u
}

define i64 @add64(i64 %a, i64 %b) {
  %r = add i64 %a, %b
  ret i64 %r
}