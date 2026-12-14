ENTRY(Reset_Handler)
/* Zig 0.13 requests _start explicitly. Keep both entry points identical. */
_start = Reset_Handler;
MEMORY {
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 512K
    /* Restrict to the first SRAM bank. */
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 80K
}
_stack = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS {
    .vectors : { KEEP(*(.vectors)) } > FLASH
    .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH
    .data : {
        . = ALIGN(4);
        _data = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT> FLASH
    _sidata = LOADADDR(.data);
    .bss (NOLOAD) : {
        . = ALIGN(4);
        _bss = .;
        *(.bss*) *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM
    ASSERT(_ebss + 2048 <= _stack, "Less than 2K stack")
}
