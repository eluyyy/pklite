.section .text.boot
.global _start
.global __stack_top
.global __bss_start
.global __bss_end

_start:
    mrs x0, CurrentEL
    lsr x0, x0, #2
    cmp x0, #2
    b.eq boot_el2
    b hang

boot_el2:
    ldr x0, =__stack_top
    mov sp, x0

    ldr x0, =__bss_start
    ldr x1, =__bss_end
    cmp x0, x1
    b.hs bss_done
bss_loop:
    str xzr, [x0], #8
    cmp x0, x1
    b.lo bss_loop
bss_done:
    ldr x0, =vectors
    msr vbar_el2, x0

    bl hv_main

hang:
    wfe
    b hang
