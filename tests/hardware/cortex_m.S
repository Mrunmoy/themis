/* SPDX-License-Identifier: MIT */
.syntax unified
.thumb
.section .vectors,"a",%progbits
.word stack_top
.word entry
.rept 14
.word trap
.endr
.section .text.entry,"ax",%progbits
.global entry
.thumb_func
entry:
 cpsid i
 ldr r0, =stack_bottom
 ldr r1, =stack_top
 ldr r2, =0xa5a5a5a5
1: cmp r0, r1
 bhs 2f
 str r2, [r0], #4
 b 1b
2: mov sp, r1
 ldr r0, =bss_start
 ldr r1, =bss_end
 movs r2, #0
3: cmp r0, r1
 bhs 4f
 str r2, [r0], #4
 b 3b
4: bl run_qualification
trap: b trap
