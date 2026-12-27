# local file, ours: what src/picture.c needs from the CPU

########################
# Calls the C function in $at with Memory as its argument and keeps every register
########################
CALL_PICTURE:
    addi $sp, $sp, -104
    sw $v0, 32($sp)
    sw $v1, 36($sp)
    sw $a0, 40($sp)
    sw $a1, 44($sp)
    sw $a2, 48($sp)
    sw $a3, 52($sp)
    sw $t0, 56($sp)
    sw $t1, 60($sp)
    sw $t2, 64($sp)
    sw $t3, 68($sp)
    sw $t4, 72($sp)
    sw $t5, 76($sp)
    sw $t6, 80($sp)
    sw $t7, 84($sp)
    sw $t8, 88($sp)
    sw $t9, 92($sp)
    sw $ra, 96($sp)
    jalr $ra, $at
    move $a0, Memory
    lw $v0, 32($sp)
    lw $v1, 36($sp)
    lw $a0, 40($sp)
    lw $a1, 44($sp)
    lw $a2, 48($sp)
    lw $a3, 52($sp)
    lw $t0, 56($sp)
    lw $t1, 60($sp)
    lw $t2, 64($sp)
    lw $t3, 68($sp)
    lw $t4, 72($sp)
    lw $t5, 76($sp)
    lw $t6, 80($sp)
    lw $t7, 84($sp)
    lw $t8, 88($sp)
    lw $t9, 92($sp)
    lw $ra, 96($sp)
    jr $ra
    addi $sp, $sp, 104

########################
# Keeps the picture registers of line TMP3 and guards video RAM until the line is drawn
# Stomps on $at, TMP2
########################
RECORD_LINE:
    sll $at, TMP3, 4
    la TMP2, gLines
    addu TMP2, TMP2, $at
    lw $at, (MEMORY_MISC_START + 0x140)(Memory) # FF40
    sw $at, 0(TMP2)
    lw $at, (MEMORY_MISC_START + 0x144)(Memory)
    sw $at, 4(TMP2)
    lw $at, (MEMORY_MISC_START + 0x148)(Memory)
    sw $at, 8(TMP2)
    # how much longer than 43 cycles phase 3 is, in cycles: scrolling, window, sprites
    la $at, gSpriteDots
    addu $at, $at, TMP3
    lbu $at, 0($at)
    lbu $v1, 3(TMP2)
    andi $v1, $v1, 7
    addu $v1, $v1, $at
    lbu $at, 0(TMP2)
    andi $at, $at, 0x20
    beqz $at, _RECORD_LINE_NO_WINDOW
    lbu $at, 10(TMP2)
    slt $at, TMP3, $at
    bnez $at, _RECORD_LINE_NO_WINDOW
    lbu $at, 11(TMP2)
    sltiu $at, $at, 167
    beqz $at, _RECORD_LINE_NO_WINDOW
    nop
    addiu $v1, $v1, 6
_RECORD_LINE_NO_WINDOW:
    srl $v1, $v1, 2
    lui $at, %hi(gPhase3Extra)
    sw $v1, %lo(gPhase3Extra)($at)
    la $at, WRITE_VRAM_GUARDED
    sw $at, (MEMORY_WRITE_TABLE + 4 * 8)(Memory)
    sw $at, (MEMORY_WRITE_TABLE + 4 * 9)(Memory)
    la TMP2, gLinesRecorded
    addi $at, TMP3, 1
    sw $at, 0(TMP2)
    bnez TMP3, _RECORD_LINE_LATER
    nop
    sw $zero, 4(TMP2) # gLinesSent. A new picture, also after the LCD was off
    lw $v1, 8(TMP2) # sprites changed
    bnez $v1, _RECORD_LINE_SPRITES
    nop
_RECORD_LINE_LATER:
    andi $at, $at, 7
    beqz $at, _RECORD_LINE_SEND # eight lines at once
    nop
    jr $ra
    nop
_RECORD_LINE_SPRITES:
    la $at, picture_sprites
    j CALL_PICTURE
    nop
_RECORD_LINE_SEND:
    la $at, picture_send
    j CALL_PICTURE
    nop

########################
# First write to video RAM after a line: that line has to be drawn before
########################
WRITE_VRAM_GUARDED:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    la $at, picture_finish
    jal CALL_PICTURE
    nop
    lw $ra, 0($sp)
    j GB_DO_WRITE_CALL
    addi $sp, $sp, 8

########################
# The same for the block copy of the Color, which writes without the table
########################
BLOCK_COPY_GUARD:
    la $at, WRITE_VRAM_GUARDED
    lw TMP2, (MEMORY_WRITE_TABLE + 4 * 8)(Memory)
    bne $at, TMP2, _BLOCK_COPY_GUARD_NONE
    nop
    la $at, picture_finish
    j CALL_PICTURE
    nop
_BLOCK_COPY_GUARD_NONE:
    jr $ra
    nop

########################
# Sprite memory: the lines so far need the old one
########################
WRITE_SPRITE:
    la TMP2, gLinesRecorded
    sw TMP2, 8(TMP2) # sprites changed
    lw $at, 0(TMP2)
    lw TMP2, 4(TMP2) # gLinesSent
    beq $at, TMP2, _GB_BASIC_REGISTER_WRITE
    nop
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    la $at, picture_send
    jal CALL_PICTURE
    nop
    lw $ra, 0($sp)
    j _GB_BASIC_REGISTER_WRITE
    addi $sp, $sp, 8
