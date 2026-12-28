# local file, ours: calls into C, for src/gb.c and src/picture.c

########################
# Calls the C function in $at with Memory, $v0, ADDR, VAL and keeps every register
########################
CALL_C:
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
    move $a0, Memory
    move $a1, $v0
    move $a2, ADDR
    jalr $ra, $at
    move $a3, VAL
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
# A write to a sound register or DIV, and the state of the sound before NR52 is read
########################
_GB_SET_SOUND_REGISTER:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal GB_CALC_UNSCALED_CLOCKS
    nop
    la $at, setSoundRegister
    j _CALL_SOUND
    nop
SYNC_SOUND:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal GB_CALC_UNSCALED_CLOCKS
    nop
    la $at, tickAudio
_CALL_SOUND:
    jal CALL_C
    nop
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8
