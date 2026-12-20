OUTPUT_ARCH(riscv)
ENTRY(_start)
MEMORY {
  FLASH (rx)  : ORIGIN = 0x80000000, LENGTH = 1M
  RAM   (rwx) : ORIGIN = 0x40000000, LENGTH = 256K
}
SECTIONS {
  .text : { KEEP(*(.init)) *(.text .text.*) *(.rodata .rodata.*) . = ALIGN(4); } > FLASH
  .data : {
    __data_start = .;
    *(.sdata .sdata.* .data .data.*)
    . = ALIGN(4); __data_end = .;
  } > RAM AT > FLASH
  __data_load = LOADADDR(.data);
  __global_pointer$ = __data_start + 0x800;
  .bss (NOLOAD) : {
    __bss_start = .;
    *(.sbss .sbss.* .bss .bss.*) *(COMMON)
    . = ALIGN(4); __bss_end = .;
  } > RAM
  PROVIDE(end = __bss_end);
  PROVIDE(_end = __bss_end);
  __stack_top = ORIGIN(RAM) + LENGTH(RAM);
  ASSERT(__bss_end + 2048 <= __stack_top, "Insufficient space for stack")
}
