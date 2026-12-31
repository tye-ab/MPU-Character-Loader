MEMORY { extram : ORIGIN = 0x81000000, LENGTH = 64M
         rom : ORIGIN = 0, LENGTH = 64M }
SECTIONS {
    .text : { *(.text*) } >extram AT >rom
    .rodata : { *(.rodata*) } >extram AT >rom
    .data : { *(.data*) *(.sdata*) LONG(0) } >extram AT >rom
    .got : { *(.got*) } >extram AT >rom
    .bss (NOLOAD) : { *(.bss*) *(.sbss*) *(COMMON) } >extram
    /DISCARD/ : { *(.MIPS.abiflags) *(.reginfo) *(.pdr) *(.comment) *(.note*) *(.gnu.attributes) }
}
