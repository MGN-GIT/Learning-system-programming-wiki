	.file	"all.ll"
	.text
	.globl	arith                           # -- Begin function arith
	.p2align	2
	.type	arith,@function
arith:                                  # @arith
# %bb.0:
	sub	r2, r0, r1
	mul	r2, r2, r0
	div	r1, r2, r1
	xor	r0, r1, r0
	ret
.Lfunc_end0:
	.size	arith, .Lfunc_end0-arith
                                        # -- End function
	.globl	imm                             # -- Begin function imm
	.p2align	2
	.type	imm,@function
imm:                                    # @imm
# %bb.0:
	addi	r0, r0, 42
	ret
.Lfunc_end1:
	.size	imm, .Lfunc_end1-imm
                                        # -- End function
	.globl	bigconst                        # -- Begin function bigconst
	.p2align	2
	.type	bigconst,@function
bigconst:                               # @bigconst
# %bb.0:
	li	r0, 305419896
	ret
.Lfunc_end2:
	.size	bigconst, .Lfunc_end2-bigconst
                                        # -- End function
	.globl	shifts                          # -- Begin function shifts
	.p2align	2
	.type	shifts,@function
shifts:                                 # @shifts
# %bb.0:
	slli	r0, r0, 3
	srl	r0, r0, r1
	ret
.Lfunc_end3:
	.size	shifts, .Lfunc_end3-shifts
                                        # -- End function
	.globl	cmp_slt                         # -- Begin function cmp_slt
	.p2align	2
	.type	cmp_slt,@function
cmp_slt:                                # @cmp_slt
# %bb.0:
	slt	r0, r0, r1
	ret
.Lfunc_end4:
	.size	cmp_slt, .Lfunc_end4-cmp_slt
                                        # -- End function
	.globl	cmp_ugt                         # -- Begin function cmp_ugt
	.p2align	2
	.type	cmp_ugt,@function
cmp_ugt:                                # @cmp_ugt
# %bb.0:
	sltu	r0, r1, r0
	ret
.Lfunc_end5:
	.size	cmp_ugt, .Lfunc_end5-cmp_ugt
                                        # -- End function
	.globl	max                             # -- Begin function max
	.p2align	2
	.type	max,@function
max:                                    # @max
# %bb.0:
	slt	r2, r1, r0
	li	r3, 0
	sub	r2, r3, r2
	xor	r0, r0, r1
	and	r0, r0, r2
	xor	r0, r1, r0
	ret
.Lfunc_end6:
	.size	max, .Lfunc_end6-max
                                        # -- End function
	.globl	local                           # -- Begin function local
	.p2align	2
	.type	local,@function
local:                                  # @local
# %bb.0:
	addi	sp, sp, -8
	sw	r0, 4(sp)
	lw	r0, 4(sp)
	addi	sp, sp, 8
	ret
.Lfunc_end7:
	.size	local, .Lfunc_end7-local
                                        # -- End function
	.globl	global_inc                      # -- Begin function global_inc
	.p2align	2
	.type	global_inc,@function
global_inc:                             # @global_inc
# %bb.0:
	la	r1, counter
	lw	r0, 0(r1)
	addi	r0, r0, 1
	sw	r0, 0(r1)
	ret
.Lfunc_end8:
	.size	global_inc, .Lfunc_end8-global_inc
                                        # -- End function
	.globl	byte_load                       # -- Begin function byte_load
	.p2align	2
	.type	byte_load,@function
byte_load:                              # @byte_load
# %bb.0:
	lb	r0, 3(r0)
	ret
.Lfunc_end9:
	.size	byte_load, .Lfunc_end9-byte_load
                                        # -- End function
	.globl	half_store                      # -- Begin function half_store
	.p2align	2
	.type	half_store,@function
half_store:                             # @half_store
# %bb.0:
	sh	r1, 4(r0)
	ret
.Lfunc_end10:
	.size	half_store, .Lfunc_end10-half_store
                                        # -- End function
	.globl	branch                          # -- Begin function branch
	.p2align	2
	.type	branch,@function
branch:                                 # @branch
# %bb.0:                                # %entry
	sne	r2, r0, r1
	bnez	r2, .LBB11_2
# %bb.1:                                # %then
	li	r0, 1
	ret
.LBB11_2:                               # %else
	sub	r0, r0, r1
	ret
.Lfunc_end11:
	.size	branch, .Lfunc_end11-branch
                                        # -- End function
	.globl	sum_to                          # -- Begin function sum_to
	.p2align	2
	.type	sum_to,@function
sum_to:                                 # @sum_to
# %bb.0:                                # %entry
	mv	r1, r0
	li	r0, 0
	li	r2, 0
.LBB12_1:                               # %loop
                                        # =>This Inner Loop Header: Depth=1
	add	r0, r0, r2
	addi	r2, r2, 1
	slt	r3, r2, r1
	bnez	r3, .LBB12_1
# %bb.2:                                # %exit
	ret
.Lfunc_end12:
	.size	sum_to, .Lfunc_end12-sum_to
                                        # -- End function
	.globl	call_stack_args                 # -- Begin function call_stack_args
	.p2align	2
	.type	call_stack_args,@function
call_stack_args:                        # @call_stack_args
# %bb.0:
	addi	sp, sp, -16
	sw	lr, 12(sp)                      # 4-byte Folded Spill
	sw	r8, 8(sp)                       # 4-byte Folded Spill
	mv	r8, r0
	li	r0, 6
	sw	r0, 4(sp)
	li	r0, 5
	sw	r0, 0(sp)
	mv	r0, r8
	li	r1, 2
	li	r2, 3
	li	r3, 4
	call	callee6
	add	r0, r0, r8
	lw	r8, 8(sp)                       # 4-byte Folded Reload
	lw	lr, 12(sp)                      # 4-byte Folded Reload
	addi	sp, sp, 16
	ret
.Lfunc_end13:
	.size	call_stack_args, .Lfunc_end13-call_stack_args
                                        # -- End function
	.globl	sixth_arg                       # -- Begin function sixth_arg
	.p2align	2
	.type	sixth_arg,@function
sixth_arg:                              # @sixth_arg
# %bb.0:
	lw	r0, 4(sp)
	lw	r1, 0(sp)
	add	r0, r1, r0
	ret
.Lfunc_end14:
	.size	sixth_arg, .Lfunc_end14-sixth_arg
                                        # -- End function
	.globl	keeps_values                    # -- Begin function keeps_values
	.p2align	2
	.type	keeps_values,@function
keeps_values:                           # @keeps_values
# %bb.0:
	addi	sp, sp, -16
	sw	lr, 12(sp)                      # 4-byte Folded Spill
	sw	r8, 8(sp)                       # 4-byte Folded Spill
	sw	r9, 4(sp)                       # 4-byte Folded Spill
	sw	r10, 0(sp)                      # 4-byte Folded Spill
	mv	r8, r1
	mv	r9, r0
	call	g
	mv	r10, r0
	mv	r0, r8
	call	g
	add	r0, r10, r0
	add	r0, r0, r9
	add	r0, r0, r8
	lw	r10, 0(sp)                      # 4-byte Folded Reload
	lw	r9, 4(sp)                       # 4-byte Folded Reload
	lw	r8, 8(sp)                       # 4-byte Folded Reload
	lw	lr, 12(sp)                      # 4-byte Folded Reload
	addi	sp, sp, 16
	ret
.Lfunc_end15:
	.size	keeps_values, .Lfunc_end15-keeps_values
                                        # -- End function
	.globl	add64                           # -- Begin function add64
	.p2align	2
	.type	add64,@function
add64:                                  # @add64
# %bb.0:
	add	r1, r1, r3
	add	r2, r0, r2
	sltu	r0, r2, r0
	add	r1, r1, r0
	mv	r0, r2
	ret
.Lfunc_end16:
	.size	add64, .Lfunc_end16-add64
                                        # -- End function
	.type	counter,@object                 # @counter
	.section	.bss,"aw",@nobits
	.globl	counter
	.p2align	2, 0x0
counter:
	.long	0                               # 0x0
	.size	counter, 4

	.type	bytes,@object                   # @bytes
	.globl	bytes
bytes:
	.zero	4
	.size	bytes, 4

	.section	".note.GNU-stack","",@progbits
