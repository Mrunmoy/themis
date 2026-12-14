/* SPDX-License-Identifier: MIT */
.syntax unified
.arm
.section .text.entry,"ax",%progbits
.global entry
entry:
 cpsid if
 ldr r0, =stack_bottom
 ldr r1, =stack_top
 ldr r2, =0xa5a5a5a5
1: cmp r0,r1
 strlo r2,[r0],#4
 blo 1b
 mov sp,r1
 ldr r0,=bss_start
 ldr r1,=bss_end
 mov r2,#0
2: cmp r0,r1
 strlo r2,[r0],#4
 blo 2b
 bl run_qualification
3: b 3b
