/* SPDX-License-Identifier: MIT */
/* Pi 4B bring-up stub. Linked at 0x80000 so start4.elf can jump here with the MMU off. */
.section .text.boot, "ax"
.global _start
_start:
    mrs     x10, mpidr_el1
    and     x10, x10, #0xff
    cbnz    x10, 2f

    ldr     x0, =0x88000
    mov     sp, x0

    adrp    x0, __bss_start
    add     x0, x0, :lo12:__bss_start
    adrp    x1, __bss_end
    add     x1, x1, :lo12:__bss_end
1:  cmp     x0, x1
    b.hs    3f
    stp     xzr, xzr, [x0], #16
    b       1b
3:  bl      pi4b_el2_main
2:  wfe
    b       2b
