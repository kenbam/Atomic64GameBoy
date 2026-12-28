# local file, ours: what src/picture.c needs from the CPU

.ifndef EARLY_CYCLES
.equ EARLY_CYCLES, 13
.endif
    .data
    .align 2
gLineStart: .word 0
    .text

########################
# Keeps the picture registers of line TMP3 and guards video RAM until the line is drawn
# Stomps on $at, TMP2
########################
RECORD_LINE:
    lui $at, %hi(gLinesRecorded + 8) # sprites changed, also in the middle of a picture
    lw $at, %lo(gLinesRecorded + 8)($at)
    beqz $at, _RECORD_LINE_START
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    la $at, picture_sprites
    jal CALL_C
    nop
    lw $ra, 0($sp)
_RECORD_LINE_START:
    addi $sp, $sp, 8
    lui $at, %hi(gLineStart)
    sw TMP4, %lo(gLineStart)($at)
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
_RECORD_LINE_LATER:
    jr $ra
    nop
########################
# At the end of a line: eight lines go to the RSP at once
########################
SEND_LINES:
    la TMP2, gLinesRecorded
    lw $at, 0(TMP2)
    lw TMP2, 4(TMP2) # gLinesSent
    beq $at, TMP2, _SEND_LINES_NONE
    andi $at, $at, 7
    bnez $at, _SEND_LINES_NONE
    la $at, picture_send
    j CALL_C
    nop
_SEND_LINES_NONE:
    jr $ra
    nop

########################
# A new scroll value counts from the next tile on. We draw lines with one value, so it is the one that most of the
# line has: the new one if it comes in the first third. The lowest three bits of SCX are taken at the start,
# so with a smaller value in them the later tiles are one to the left
########################
_GB_WRITE_SCROLL:
    read_register_direct $at, REG_LCDC_STATUS
    andi $at, $at, REG_LCDC_STATUS_MODE
    xori $at, $at, 3
    bnez $at, _GB_WRITE_REGISTER
    lui $at, %hi(gLineStart)
    lw $at, %lo(gLineStart)($at)
    sub $at, CYCLES_RUN, $at
    read_register_direct TMP2, REG_KEY1
    srl TMP2, TMP2, 7
    srlv $at, $at, TMP2
    slti $at, $at, EARLY_CYCLES
    beqz $at, _GB_WRITE_REGISTER
    read_register_direct TMP2, REG_LY
    lui $at, %hi(gLinesState + 4)
    lw $at, %lo(gLinesState + 4)($at)
    slt $at, TMP2, $at
    bnez $at, _GB_WRITE_REGISTER # the RSP has it already
    sll TMP2, TMP2, 4
    la $at, gLines
    addu TMP2, TMP2, $at
    andi $at, ADDR, 1
    beqz $at, _GB_WRITE_REGISTER # SCY
    sb VAL, 2(TMP2)
    # that was SCX, so SCY needs its old value again
    read_register_direct $at, REG_SCY
    sb $at, 2(TMP2)
    lbu $at, 3(TMP2)
    andi $at, $at, 7
    sub TMP3, VAL, $at
    andi TMP3, TMP3, 0xF8
    or $at, $at, TMP3
    j _GB_WRITE_REGISTER
    sb $at, 3(TMP2)

########################
# First write to video RAM after a line: the RSP gets that line first, without waiting for it
########################
WRITE_VRAM_GUARDED:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    la $at, picture_finish
    jal CALL_C
    nop
    lw $ra, 0($sp)
    j GB_DO_WRITE_CALL
    addi $sp, $sp, 8

########################
# Writes until the next line. The RSP draws from a copy, gVramMarks says which 16 bytes of it are old
# Behind the marks of a bank, one byte for each 32 of them says whether to look at all
# Stomps on $at, TMP2, ADDR
########################
.global WRITE_VRAM_MARKED
WRITE_VRAM_MARKED:
    lw $at, (MEMORY_ADDR_TABLE + 4 * 8)(Memory)
    andi TMP2, ADDR, 0x1FFF
    addu $at, $at, TMP2
    sb VAL, 0($at)
    lui $at, %hi(gVramMarks)
    lw $at, %lo(gVramMarks)($at)
    srl TMP2, TMP2, 4
    addu ADDR, $at, TMP2
    srl TMP2, TMP2, 5
    addu $at, $at, TMP2
    li TMP2, 1
    sb TMP2, 0(ADDR)
    jr $ra
    sb TMP2, 0x200($at)

########################
# The same for the block copy of the Color, which writes without the table
########################
BLOCK_COPY_GUARD:
    la $at, WRITE_VRAM_GUARDED
    lw TMP2, (MEMORY_WRITE_TABLE + 4 * 8)(Memory)
    bne $at, TMP2, _BLOCK_COPY_GUARD_NONE
    nop
    la $at, picture_finish
    j CALL_C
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
    sw TMP2, 16(TMP2) # and need a new copy
    lw $at, 0(TMP2)
    lw TMP2, 4(TMP2) # gLinesSent
    beq $at, TMP2, _GB_BASIC_REGISTER_WRITE
    nop
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    la $at, picture_send
    jal CALL_C
    nop
    lw $ra, 0($sp)
    j _GB_BASIC_REGISTER_WRITE
    addi $sp, $sp, 8
