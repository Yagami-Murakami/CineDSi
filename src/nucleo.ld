SECTIONS{ . = 0x1ff2f50; .text : { *(.text.entry) *(.text*) *(.rodata*) *(.data*) } /DISCARD/ : { *(.ARM*) *(.comment) *(.note*) } }
orig = 0x1ff1978; coltab = 0x207aed4; memset = 0x209e9fc;
