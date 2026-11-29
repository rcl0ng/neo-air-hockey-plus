#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.balign 16
.global menu_adpcm
menu_adpcm:
.incbin "generated/menu.adp"
.global loss_adpcm
loss_adpcm:
.incbin "generated/loss.adp"
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
