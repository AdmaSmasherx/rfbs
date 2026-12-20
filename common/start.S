/* Single-hart, machine-mode reset for K1921VG015. No C runtime is needed. */
.section .init,"ax",@progbits
.globl _start
_start:
    csrw mie, zero
    csrci mstatus, 8
    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop
    la sp, __stack_top
    la t0, unexpected_trap
    csrw mtvec, t0
    /* Clear retained RTC history as in the NIIET startup. */
    li t0, 0x38011008
    sw zero, 0(t0)
    la t0, __data_load
    la t1, __data_start
    la t2, __data_end
copy_data:
    beq t1, t2, clear_begin
    lw t3, 0(t0)
    sw t3, 0(t1)
    addi t0, t0, 4
    addi t1, t1, 4
    j copy_data
clear_begin:
    la t1, __bss_start
    la t2, __bss_end
clear_bss:
    beq t1, t2, run_main
    sw zero, 0(t1)
    addi t1, t1, 4
    j clear_bss
run_main:
    call main
.balign 64
unexpected_trap:
    j unexpected_trap
