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
_READ_LCD_NOW_SCREEN:
    li $at, CPU_STOPPING_POINT_TYPE_SCREEN_2
    bne TMP2, $at, _READ_LCD_NOW_KNOWN
    lw $at, (CPU_STATE_STOPPING_POINTS - CPU_STATE_STOPPING_POINT_SIZE)($v0)
    srl $at, $at, 8 # lines 0 to 143 show in LY a cycle later than those of VBlank
    beq $at, CYCLES_RUN, _READ_LCD_NOW_PLAIN
_READ_LCD_NOW_KNOWN:
    nop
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
    bne ADDR, $at, _READ_LCD_NOW_RETURN
    nop
    ori $v0, $v0, 0x80 # no use, always set
_READ_LCD_NOW_RETURN:
    jr $ra
    nop
_READ_LCD_NOW_PLAIN:
    li $at, REG_LCDC_STATUS
    bne ADDR, $at, _GB_DO_READ_REGISTERS_DIRECT
    nop
    read_register_direct $v0, REG_LCDC_STATUS
    jr $ra
    ori $v0, $v0, 0x80
