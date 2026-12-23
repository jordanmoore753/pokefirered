/* Tests live in memory that a real console leaves empty. See emulator.c. */
SECTIONS
{
    . = 0x0A000000;
    .text : { *(.text*) }
    .tests ALIGN(4) :
    {
        gTestsStart = .;
        KEEP(*(.tests))
        gTestsEnd = .;
    }
    .rodata ALIGN(4) : { *(.rodata* .data*) }

    . = 0x0B000000;
    .bss (NOLOAD) : { *(ewram_data .bss* COMMON) }

    /DISCARD/ : { *(.comment .note* .ARM.attributes) }
}
