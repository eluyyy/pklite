.section .text
.global enter_el1
enter_el1:
    msr vttbr_el2, x2
    msr ttbr0_el1, x3
    msr tcr_el1, x4
    msr mair_el1, x5

    mrs x6, sctlr_el1
    orr x6, x6, #(1 << 0)
    orr x6, x6, #(1 << 2)
    orr x6, x6, #(1 << 12)
    msr sctlr_el1, x6
    isb

    msr sp_el1, x1
    msr elr_el2, x0
    mov x6, #0x3c5
    msr spsr_el2, x6
    eret
