#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.balign 16
.global assets_blob
assets_blob:
.incbin "generated/assets.bin"
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
