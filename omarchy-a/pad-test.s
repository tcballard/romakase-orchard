@ Original, silent mGBA input diagnostic. No firmware or vendor logo.
@ arm-none-eabi-as -o pad.o pad-test.s && arm-none-eabi-objcopy -O binary pad.o Pad.gba
.cpu arm7tdmi
.arm
.text
    b boot
    .org 0xa0
    .ascii "PAD TEST    RKP100"
    .byte 0x96
    .org 0xc0
boot:
    mov r0, #0x04000000
    ldr r1, =0x403
    strh r1, [r0]
    mov r1, #0x06000000
    ldr r2, =0x20a420a4
    mov r3, #19200
clear:
    str r2, [r1], #4
    subs r3, #1
    bne clear
    ldr r9, =0x04000130
frame:
    ldrh r10, [r9]
    adr r8, keys
    mov r11, #1
key:
    ldr r1, [r8], #4
    ldr r2, [r8], #4
    tst r10, r11
    ldreq r3, =0x57f3
    ldrne r3, =0x7e8f
    mov r4, #5
row:
    mov r5, #5
pixel:
    tst r2, #1
    moveq r6, #0x3100
    movne r6, r3
    strh r6, [r1]
    strh r6, [r1, #2]
    add r7, r1, #480
    strh r6, [r7]
    strh r6, [r7, #2]
    add r1, #4
    mov r2, r2, lsr #1
    subs r5, #1
    bne pixel
    add r1, #940
    subs r4, #1
    bne row
    mov r11, r11, lsl #1
    cmp r11, #1024
    bne key
    b frame
    .ltorg
@ Coordinates and five 5-bit scan lines, in KEYINPUT order.
.macro glyph x,y,a,b,c,d,e
    .word 0x06000000 + (240 * \y + \x) * 2
    .word \a + (\b << 5) + (\c << 10) + (\d << 15) + (\e << 20)
.endm
keys:
    glyph 165,68,14,17,31,17,17  @ A
    glyph 150,78,15,17,15,17,15  @ B
    glyph 106,93,30,1,14,16,15   @ Select
    glyph 124,93,31,4,4,4,4      @ Start
    glyph 92,73,4,8,31,8,4
    glyph 64,73,4,2,31,2,4
    glyph 78,59,4,14,21,4,4
    glyph 78,87,4,4,21,14,4
    glyph 165,44,15,17,15,9,17   @ R
    glyph 64,44,1,1,1,1,31       @ L
    .org 4096
