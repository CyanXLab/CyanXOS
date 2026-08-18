/* CyanxOS - Linker Script with Multiboot at Start */

/* Entry point will be set via command line: --entry=_entry */
/* ENTRY(_entry) - Disabled for MinGW PE compatibility */

/* PE format settings */
IMAGE_BASE = 0x100000;

SECTIONS
{
    /* Kernel starts at 1MB */
    . = IMAGE_BASE;

    /* CRITICAL: .multiboot MUST be first, before .text */
    .multiboot :
    {
        *(.multiboot)
    }

    .text :
    {
        *(.text)
        *(.text.*)
    }

    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
    }

    .data :
    {
        *(.data)
        *(.data.*)
    }

    .bss :
    {
        _bss_start = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        _bss_end = .;
    }

    /* Align to page boundary */
    . = ALIGN(4096);
    _kernel_end = .;

    /* Discard unwanted sections */
    /DISCARD/ :
    {
        *(.comment)
        *(.note.*)
        *(.eh_frame*)
    }
}