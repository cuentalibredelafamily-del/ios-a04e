// A04e first-stage test payload entry.
// Entered by Samsung LK like an arm64 Linux kernel: MMU off, x0 = FDT address.
    .section .text.boot, "ax"
    .global _start
_start:
    mrs     x1, mpidr_el1
    and     x1, x1, #0xff
    cbnz    x1, 2f              // only CPU0 runs; others park
    ldr     x2, =_stack_top
    mov     sp, x2
    bl      boot_main          // x0 (FDT) is passed through
2:
    wfe
    b       2b
