# local file, ours

########################
# LY and STAT as they are after the next event, which waits until the instruction is over
# ADDR: FF40 or higher. Stomps on $at, $v1, TMP2
########################
READ_LCD_NOW:
    li $at, REG_LY
    beq ADDR, $at, _READ_LCD_NOW_EVENT
    li $at, REG_LCDC_STATUS
    bne ADDR, $at, _GB_DO_READ_REGISTERS_DIRECT
    sltu $at, CycleTo, CYCLES_RUN # STAT shows a new phase a cycle later than LY the new line
    beqz $at, _GB_DO_READ_REGISTERS_DIRECT
    nop
_READ_LCD_NOW_EVENT:
    lw TMP2, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add TMP2, TMP2, CPUState
    lw TMP2, CPU_STATE_STOPPING_POINTS(TMP2)
    andi TMP2, TMP2, 0xFF
    read_register_direct $v0, REG_LY
    read_register_direct $v1, REG_LCDC_STATUS
    li $at, CPU_STOPPING_POINT_TYPE_SCREEN_FINAL_LINE
    beq TMP2, $at, _READ_LCD_NOW_LINE
    move $at, $v0
    sltiu $at, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_3 + 1
    beqz $at, _GB_DO_READ_REGISTERS_DIRECT # not from the screen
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
    jr $ra
    nop
