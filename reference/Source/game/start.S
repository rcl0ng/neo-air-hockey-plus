.section .header,"ax"
.long 0x10f300,0xc00402
.org 0x64
.long vblank,irq,irq
.org 0x100
.ascii "NEO-GEO\0"
.word 0x7777
.long 0x20000,0x10ec00
.word 0
.byte 2,0
.long dips,dips,dips
.word 0x4ef9
.long user
.word 0x4ef9
.long userstart
.word 0x4ef9
.long userend
.word 0x4ef9
.long userend
.org 0x182
.long security
.org 0x200
dips:
.ascii "NEO-AIR-HOCKEY  "
.word 0xffff,0xffff
.byte 0,0
.balign 2
security:
.long 0x76004a6d,0x0a146600,0x003c206d,0x0a043e2d
.long 0x0a0813c0,0x00300001,0x32100c01,0x00ff671a
.long 0x30280002,0xb02d0ace,0x66103028,0x0004b02d
.long 0x0acf6606,0xb22d0ad0,0x67085088,0x51cfffd4
.long 0x36074e75,0x206d0a04,0x3e2d0a08,0x3210e049
.long 0x0c0100ff,0x671a3010,0xb02d0ace,0x66123028
.long 0x0002e048,0xb02d0acf,0x6606b22d,0x0ad06708
.long 0x588851cf,0xffd83607
.word 0x4e75
.balign 2
vblank:
 btst #7,0x10fd80
 beq biosirq
 move.w #4,0x3c000c
 addq.w #1,0x10ed00
 rte
biosirq:
 jmp 0xc00438
irq:
 move.w #7,0x3c000c
 rte
userend:
 rts
userstart:
 rts
user:
 move.b %d0,0x300001
 tst.b 0x10fdae
 beq returnbios
 move.w #0x2700,%sr
 lea 0x10f300,%sp
 lea __bss_start,%a0
 lea __bss_end,%a1
1: cmpa.l %a1,%a0
 bcc 2f
 clr.b (%a0)+
 bra 1b
2:
 bset #7,0x10fd80
 move.b #0,0x3a001b
 move.b #0,0x3a001f
 move.b #0,0x3a0001
 move.w #0,0x3c0006
 move.w #7,0x3c000c
 move.w #0x2000,%sr
 jsr game_main
returnbios:
 jmp 0xc00444

.section .text
.global __mulsi3
__mulsi3:
 move.l 4(%sp),%d0
 move.l 8(%sp),%d1
 move.l %d2,-(%sp)
 move.l %d0,%d2
 mulu.w %d1,%d2
 swap %d0
 mulu.w %d1,%d0
 swap %d1
 mulu.w 10(%sp),%d1
 add.w %d1,%d0
 swap %d0
 clr.w %d0
 add.l %d2,%d0
 move.l (%sp)+,%d2
 rts
