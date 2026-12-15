/* SPDX-License-Identifier: MIT */
.syntax unified
.thumb
.text
.global on_test_stack
.thumb_func
on_test_stack:
 push {r4, lr}
 mov r4, sp
 mov sp, r0
 mov r0, r2
 blx r1
 mov sp, r4
 pop {r4, pc}
