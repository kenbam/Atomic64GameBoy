# local file, ours

########################
# LY and STAT as they are after the next event, which waits until the instruction is over
# ADDR: FF40 or higher. Stomps on $at, $v1, TMP2
########################
READ_LCD_NOW:
    li $at, REG_LY
    beq ADDR, $at, _READ_LCD_NOW_EVENT
    move $v1, CYCLES_RUN
    li $at, REG_LCDC_STATUS
    bne ADDR, $at, _GB_DO_READ_REGISTERS_DIRECT
    addi $v1, $v1, -1 # STAT shows a new phase a cycle later than LY the new line
_READ_LCD_NOW_EVENT:
    lw $v0, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add $v0, $v0, CPUState
_READ_LCD_NOW_SEARCH: # the timer or the end of the run may come before the screen
    addi $at, CPUState, CPU_STATE_STOPPING_POINT_SIZE * CPU_STATE_STOPPING_POINT_MAX_COUNT
    beq $at, $v0, _READ_LCD_NOW_PLAIN
    lw TMP2, CPU_STATE_STOPPING_POINTS($v0)
    srl $at, TMP2, 8
    sltu $at, $v1, $at
    bnez $at, _READ_LCD_NOW_PLAIN
    andi TMP2, TMP2, 0xFF
    addi $v0, $v0, CPU_STATE_STOPPING_POINT_SIZE
    sltiu $at, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_3 + 1
    bnez $at, _READ_LCD_NOW_SCREEN
    xori $at, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_FINAL_LINE
    bnez $at, _READ_LCD_NOW_SEARCH
    nop
_READ_LCD_NOW_SCREEN:
    read_register_direct $v0, REG_LY
    read_register_direct $v1, REG_LCDC_STATUS
    li $at, CPU_STOPPING_POINT_TYPE_SCREEN_FINAL_LINE
    beq TMP2, $at, _READ_LCD_NOW_LINE
    move $at, $v0
    addi TMP2, TMP2, -1 # the new phase
    srl $at, $v1, 2
    sll $at, $at, 2
    beqz TMP2, _READ_LCD_NOW_SAME_LINE # phase 0
    andi $v1, $v1, 1 # the first line follows phase 1, LY is right already
    or $v1, $v1, TMP2
    xori $v1, $v1, 3
    beqz $v1, _READ_LCD_NOW_SAME_LINE # phase 3, or 2 after 1
    or $v1, $at, TMP2
    j _READ_LCD_NOW_COMPARE
    addi $v0, $v0, 1
_READ_LCD_NOW_LINE:
    j _READ_LCD_NOW_COMPARE
    move $v0, $zero
_READ_LCD_NOW_SAME_LINE:
    or $v1, $at, TMP2
_READ_LCD_NOW_COMPARE:
    li $at, REG_LY
    beq ADDR, $at, _READ_LCD_NOW_DONE
    read_register_direct $at, REG_LYC
    andi $v1, $v1, %lo(~REG_LCDC_STATUS_LYC)
    bne $v0, $at, _READ_LCD_NOW_DONE
    move $v0, $v1
    ori $v0, $v1, REG_LCDC_STATUS_LYC
_READ_LCD_NOW_DONE:
    li $at, REG_LCDC_STATUS
    bne ADDR, $at, _READ_LCD_NOW_LY
    li $at, 153
    jr $ra
    ori $v0, $v0, 0x80 # no use, always set
_READ_LCD_NOW_LY: # line 153 shows its number for 1 cycle, on the Color 2, then 0. The comparison with LYC changes later
    bne $v0, $at, _READ_LCD_NOW_RETURN
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    bnez $at, _READ_LCD_NOW_RETURN # 3 at double speed
    lw $v1, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add $v1, $v1, CPUState
_READ_LCD_NOW_LAST: # the event that begins the line, or the one 3 cycles later
    addi $at, CPUState, CPU_STATE_STOPPING_POINT_SIZE * CPU_STATE_STOPPING_POINT_MAX_COUNT
    beq $at, $v1, _READ_LCD_NOW_RETURN
    lw TMP2, CPU_STATE_STOPPING_POINTS($v1)
    addi $v1, $v1, CPU_STATE_STOPPING_POINT_SIZE
    andi $at, TMP2, 0xFF
    srl TMP2, TMP2, 8
    xori $at, $at, CPU_STOPPING_POINT_TYPE_SCREEN_1
    beqz $at, _READ_LCD_NOW_BEGAN
    xori $at, $at, CPU_STOPPING_POINT_TYPE_SCREEN_1 ^ CPU_STOPPING_POINT_TYPE_SCREEN_FINAL_LINE
    bnez $at, _READ_LCD_NOW_LAST
    nop
    addi TMP2, TMP2, REG_LCDC_STATUS_MODE_LAST_LINE - REG_LCDC_STATUS_MODE_1_CYCLES
_READ_LCD_NOW_BEGAN:
    lbu $at, CPU_STATE_GBC(CPUState)
    add TMP2, TMP2, $at
    sltu $at, TMP2, CYCLES_RUN
    beqz $at, _READ_LCD_NOW_RETURN
    nop
    move $v0, $zero
_READ_LCD_NOW_RETURN:
    jr $ra
    nop
_READ_LCD_NOW_PLAIN:
    li $at, REG_LCDC_STATUS
    beq ADDR, $at, _READ_LCD_NOW_STAT
    lbu $at, CPU_STATE_GBC(CPUState)
    read_register_direct $v0, REG_LY
    j _READ_LCD_NOW_LY
    li $at, 153
_READ_LCD_NOW_STAT:
    bnez $at, _READ_LCD_NOW_OLD
    nop
_READ_LCD_NOW_FIRST: # on a Game Boy the first cycle of a line shows mode 0 and not LYC. Line 0 shows LYC, those from 144 on keep mode 1
    addi $at, CPUState, CPU_STATE_STOPPING_POINT_SIZE * CPU_STATE_STOPPING_POINT_MAX_COUNT
    beq $at, $v0, _READ_LCD_NOW_OLD
    lw TMP2, CPU_STATE_STOPPING_POINTS($v0)
    srl $at, TMP2, 8
    bne $at, CYCLES_RUN, _READ_LCD_NOW_OLD
    andi TMP2, TMP2, 0xFF
    addi $at, TMP2, -CPU_STOPPING_POINT_TYPE_SCREEN_1
    sltiu $at, $at, 2 # SCREEN_1 or SCREEN_2
    beqz $at, _READ_LCD_NOW_FIRST
    addi $v0, $v0, CPU_STATE_STOPPING_POINT_SIZE
    read_register_direct $v0, REG_LCDC_STATUS
    xori $at, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_2
    bnez $at, _READ_LCD_NOW_NO_LYC
    andi $at, $v0, 1
    beqz $at, _READ_LCD_NOW_NO_LYC
    nop
    j _READ_LCD_NOW_DONE
    xori $v0, $v0, 1
_READ_LCD_NOW_NO_LYC:
    j _READ_LCD_NOW_DONE
    andi $v0, $v0, %lo(~REG_LCDC_STATUS_LYC)
_READ_LCD_NOW_OLD:
    read_register_direct $v0, REG_LCDC_STATUS
    read_register_direct $at, _REG_STAT_FIRST
    xor $v0, $v0, $at
    jr $ra
    ori $v0, $v0, 0x80
