# DP32G030 Linker Script - by x7890
ENTRY(main)
MEMORY {
    SRAM (rwx): ORIGIN = 0x20000000, LENGTH = 8K
}
SECTIONS {
    .text : {
        apis = .; . += 4;
        LONG(1 | main)
        *(.text*)
        *(.data*)
        *(.bss*)
    } > SRAM
}
