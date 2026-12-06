ENTRY(Reset_Handler)
MEMORY {
  FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 64K
  RAM (rw) : ORIGIN = 0x20000000, LENGTH = 16K
}
__stack_top = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS {
  .vectors : { KEEP(*(.vectors)) } > FLASH
  .text : { *(.text*) *(.rodata*) } > FLASH
  .ARM.exidx : { *(.ARM.exidx*) } > FLASH
  .data : { *(.data*) } > RAM AT > FLASH
  .bss (NOLOAD) : { *(.bss*) *(COMMON) } > RAM
  ASSERT(SIZEOF(.data) == 0, "smoke has no data initialization")
  ASSERT(SIZEOF(.bss) <= 16, "unexpected static storage")
  ASSERT(SIZEOF(.vectors) == 8, "unexpected vector size")
  ASSERT(ADDR(.bss) + SIZEOF(.bss) + 2048 <= __stack_top, "stack reserve")
}
