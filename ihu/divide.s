@ divide.s - whole-number division for the IHU 3.0, whose Cortex-A9 has no instruction for it.
@
@ Built for that processor, the compiler calls these two (the Windows ARM names and registers):
@   r0 = divisor, r1 = dividend   ->   r0 = quotient, r1 = remainder
@ It looks for a divisor of 0 itself, before the call; here that gives 0 and the dividend.
    .syntax unified
    .thumb
    .text

    .globl __rt_udiv
    .p2align 2
    .thumb_func
__rt_udiv:
    mov     r2, r0                  @ the divisor, moved up to the dividend's highest bit
    mov     r3, r1                  @ what is left
    movs    r0, #0
    cbz     r2, 2f
    cmp     r3, r2
    blo     2f
    clz     r12, r2
    clz     r1, r3
    sub     r12, r12, r1
    lsl     r2, r2, r12
    mov     r1, #1
    lsl     r1, r1, r12             @ the quotient's bit for this place
1:  cmp     r3, r2
    itt     hs
    subhs   r3, r3, r2
    orrhs   r0, r0, r1
    lsr.w   r2, r2, #1
    lsrs    r1, r1, #1
    bne     1b
2:  mov     r1, r3
    bx      lr

    .globl __rt_sdiv
    .p2align 2
    .thumb_func
__rt_sdiv:
    push    {r3, r4, r5, lr}
    eor     r4, r0, r1              @ below 0: the quotient is negative
    mov     r5, r1                  @ the remainder has the dividend's sign
    cmp     r0, #0
    it      mi
    rsbmi   r0, r0, #0
    cmp     r1, #0
    it      mi
    rsbmi   r1, r1, #0
    bl      __rt_udiv
    cmp     r4, #0
    it      mi
    rsbmi   r0, r0, #0
    cmp     r5, #0
    it      mi
    rsbmi   r1, r1, #0
    pop     {r3, r4, r5, pc}


@ 64 bits, for libopus: r0:r1 = divisor, r2:r3 = dividend   ->   r0:r1 = quotient, r2:r3 = remainder
    .globl __rt_sdiv64
    .p2align 2
    .thumb_func
__rt_sdiv64:
    push    {r4, r5, r6, r7, r8, r9, r10, r11, r12, lr}
    eor     r10, r1, r3             @ below 0: the quotient is negative
    mov     r11, r3                 @ the remainder has the dividend's sign
    cmp     r1, #0
    bge     1f
    rsbs    r0, r0, #0
    sbc     r1, r1, r1, lsl #1
1:  cmp     r3, #0
    bge     2f
    rsbs    r2, r2, #0
    sbc     r3, r3, r3, lsl #1
2:  movs    r4, #0                  @ r4:r5 the quotient, r6:r7 what is left
    movs    r5, #0
    movs    r6, #0
    movs    r7, #0
    mov     r12, #64
3:  lsls    r2, r2, #1
    adcs    r3, r3, r3
    adcs    r6, r6, r6
    adc     r7, r7, r7
    lsls    r4, r4, #1
    adc     r5, r5, r5
    subs    r8, r6, r0
    sbcs    r9, r7, r1
    ittt    hs
    movhs   r6, r8
    movhs   r7, r9
    orrhs   r4, r4, #1
    subs    r12, r12, #1
    bne     3b
    cmp     r10, #0
    bge     4f
    rsbs    r4, r4, #0
    sbc     r5, r5, r5, lsl #1
4:  cmp     r11, #0
    bge     5f
    rsbs    r6, r6, #0
    sbc     r7, r7, r7, lsl #1
5:  mov     r0, r4
    mov     r1, r5
    mov     r2, r6
    mov     r3, r7
    pop     {r4, r5, r6, r7, r8, r9, r10, r11, r12, pc}
