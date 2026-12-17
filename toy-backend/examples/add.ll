; Smallest useful Toy test: two arguments in r0/r1, result in r0.
define i32 @add(i32 %a, i32 %b) {
  %s = add i32 %a, %b
  ret i32 %s
}