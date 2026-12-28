
########################
# Calculates when the next timer interrupt will happen
# Stomps on TMP2
########################

CALCULATE_NEXT_TIMER_INTERRUPT:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    read_register_direct TMP2, REG_TAC # load the timer attributes table
    andi $at, TMP2, REG_TAC_STOP_BIT # check if interrupts are enabled
    beqz $at, _CALCULATE_NEXT_TIMER_INTERRUPT_NONE # if timers are off, do nothing
    # input clock divider pattern is 0-> 1 << 8, 1-> 1 << 2, 2-> 1 << 4, 3-> 1 << 6
    # or (1 << (((dividerIndex - 1) & 0x3) + 1) * 2)
    addi TMP2, TMP2, -1 # 
    andi TMP2, TMP2, REG_TAC_CLOCK_SELECT
    addi TMP2, TMP2, 1
    sll TMP2, TMP2, 1
    # calculate the difference between the current time and
    # when the timer overflows
    read_register_direct $at, REG_TIMA
    sub $at, $zero, $at
    addi $at, $at, 0x100
    # shift the diffence by the clock divider
    sllv $at, $at, TMP2

    # adjust timer offset by hidden div bits
    # FULL_DIV = ((CYCLES_RUN << 2) + _REG_DIV_OFFSET)
    # CYCLES_ALREADY_RUN = (FULL_DIV >> 2) & MASK
    li TMP3, 1
    sllv TMP2, TMP3, TMP2
    addi TMP2, TMP2, -1
    read_register16_direct TMP3, _REG_DIV_OFFSET
    srl TMP3, TMP3, 2
    add TMP3, CYCLES_RUN, TMP3
    and TMP3, TMP3, TMP2
    sub $at, $at, TMP3

    add $at, CYCLES_RUN, $at # make offset relative to cycles run
    # calculate the next interrupt time
    sw $at, CPU_STATE_NEXT_TIMER(CPUState)
    sll TMP2, $at, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_TIMER_RESET
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8
    nop
_CALCULATE_NEXT_TIMER_INTERRUPT_NONE:
    la $at, 0xFFFFFFFF
    sw $at, CPU_STATE_NEXT_TIMER(CPUState)
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8

########################
# Update DIV register to the correct value
# Stomps on TMP2
########################

CALCULATE_DIV_VALUE:
    # DIV = (((CYCLES_RUN << 2) + _REG_DIV_OFFSET) >> 8) & 0xFF
    sll $v0, CYCLES_RUN, 2
    read_register16_direct $at, _REG_DIV_OFFSET
    add $v0, $v0, $at
    srl $v0, $v0, 8
    andi $v0, $v0, 0xFF
    jr $ra
    write_register_direct $v0, REG_DIV

########################
# Update TIMA register to the correct value
# Stomps on TMP2
########################

CALCULATE_TIMA_VALUE:
    lw TMP2, CPU_STATE_NEXT_TIMER(CPUState)
    addiu $v0, TMP2, 1 
    # if there is no timer running, do nothing
    beqz $v0, _CALCULATE_TIMA_VALUE_NONE 
    sltu $at, TMP2, CYCLES_RUN
    bnez $at, _CALCULATE_TIMA_VALUE_LATE # local: it ran over a cycle or more ago
    nop

    read_register_direct $at, REG_TAC # load the timer attributes table
    # input clock divider pattern is 0->256, 1->4, 2->16, 3->64
    # or (1 << (((dividerIndex - 1) & 0x3) + 1) * 2)
    addi $at, $at, -1 # 
    andi $at, $at, REG_TAC_CLOCK_SELECT
    addi $at, $at, 1
    sll $at, $at, 1

    # calculate cycles until next interrupt
    # operands intentionally swapped to avoid needing
    # to negate the result later
    sub $v0, CYCLES_RUN, TMP2
    # shift the diffence by the clock divider
    srlv $v0, $v0, $at
    andi $v0, $v0, 0xFF # mask the result

    # write TIMA register
    write_register_direct $v0, REG_TIMA

    jr $ra
    nop
_CALCULATE_TIMA_VALUE_LATE:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal TIMER_LOAD_LATE
    nop
    lw $ra, 0($sp)
    addi $sp, $sp, 8
_CALCULATE_TIMA_VALUE_NONE:
    jr $ra
    read_register_direct $v0, REG_TIMA # local: was 0
    
#############################

CHECK_FOR_INTERRUPT:
    read_register_direct TMP2, REG_INTERRUPTS_REQUESTED
    read_register_direct $at, REG_INTERRUPTS_ENABLED
    and $at, $at, TMP2
    beqz $at, _CHECK_FOR_INTERRUPT_FINISH
    nop
    sll TMP2, CYCLES_RUN, 8
    j QUEUE_STOPPING_POINT 
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_INTERRUPT
_CHECK_FOR_INTERRUPT_FINISH:
    jr $ra
    nop

#############################
# Sets the interrupt request flag and wakes up cpu if this is a new interrupt
# VAL is the requested interrupt
#############################

REQUEST_INTERRUPT:
    read_register_direct TMP2, REG_INTERRUPTS_REQUESTED
    and $at, TMP2, VAL
    bnez $at, _REQUEST_INTERRUPT_FINISH # check if the interrupt was already requested
    or TMP2, TMP2, VAL
    write_register_direct TMP2, REG_INTERRUPTS_REQUESTED

    read_register_direct $at, REG_INTERRUPTS_ENABLED
    and $at, $at, VAL
    beqz $at, _REQUEST_INTERRUPT_FINISH
    # local: asleep, a Game Boy looks in the middle of a cycle. The timer, the serial port and phase 2 ask at its start,
    # so it wakes at its end. A Color looks at the start, and always wakes a cycle later
    andi $at, VAL, INTERRUPTS_TIMER | INTERRUPTS_SERIAL
    lbu TMP2, CPU_STATE_GBC(CPUState)
    or $at, $at, TMP2
    bnez $at, _REQUEST_INTERRUPT_LATE
    lbu $at, CPU_STATE_STOP_REASON(CPUState)
    # local: except in its first cycle asleep. There it looks at the start
    xori $at, $at, STOP_REASON_HALT
    bnez $at, _REQUEST_INTERRUPT_WAKE
    lui $at, %hi(gHaltEnd)
    lw $at, %lo(gHaltEnd)($at)
    addi $at, $at, CYCLES_PER_INSTR
    xor $at, $at, CYCLES_RUN
    sltiu $at, $at, 1
    j _REQUEST_INTERRUPT_WAKE
    add CYCLES_RUN, CYCLES_RUN, $at
_REQUEST_INTERRUPT_LATE:
    lbu $at, CPU_STATE_STOP_REASON(CPUState)
    xori $at, $at, STOP_REASON_HALT
    bnez $at, _REQUEST_INTERRUPT_WAKE
    lui $at, %hi(gHaltEnd)
    lw $at, %lo(gHaltEnd)($at)
    xor $at, $at, CYCLES_RUN
    sltu $at, $zero, $at # not if it came during HALT itself
    add CYCLES_RUN, CYCLES_RUN, $at
_REQUEST_INTERRUPT_WAKE:
    sb $zero, CPU_STATE_STOP_REASON(CPUState)
    sll TMP2, CYCLES_RUN, 8
    j QUEUE_STOPPING_POINT 
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_INTERRUPT
_REQUEST_INTERRUPT_FINISH:
    jr $ra
    nop
REQUEST_INTERRUPT_EARLY: # local: for phase 2
    read_register_direct TMP2, REG_INTERRUPTS_REQUESTED
    and $at, TMP2, VAL
    bnez $at, _REQUEST_INTERRUPT_FINISH
    or TMP2, TMP2, VAL
    write_register_direct TMP2, REG_INTERRUPTS_REQUESTED
    read_register_direct $at, REG_INTERRUPTS_ENABLED
    and $at, $at, VAL
    beqz $at, _REQUEST_INTERRUPT_FINISH
    nop
    j _REQUEST_INTERRUPT_LATE
    nop

########################
# Check to unhalt the CPUState
########################

CHECK_FOR_HALT_BUG:
    lbu $at, CPU_STATE_INTERRUPTS(CPUState)
    bnez $at, CHECK_FOR_HALT_BUG_SKIP
    nop
    read_register_direct $at, REG_INTERRUPTS_REQUESTED
    read_register_direct TMP2, REG_INTERRUPTS_ENABLED
    and $at, $at, TMP2
    andi $at, $at, 0x1F
    bnez $at, CHECK_FOR_HALT_BUG_DO_IT
    nop
CHECK_FOR_HALT_BUG_SKIP:
    jr $ra
    nop
CHECK_FOR_HALT_BUG_DO_IT:
    jal GB_DO_READ
    move ADDR, GB_PC
    j DECODE_V0
    sb $zero, CPU_STATE_STOP_REASON(CPUState) # wake up from stop/halt

########################
# Checks Param0 = REG_LCDC_STATUS
#        TMP3 = REG_LY
# 
########################

CHECK_LCDC_STAT_FLAG:
    # read the mode
    andi $at, Param0, REG_LCDC_STATUS_MODE
    li $v0, REG_LCDC_H_BLANK_INT
    sllv $at, $v0, $at # flag to check by mode
    and $at, Param0, $at
    andi $at, $at, REG_LCDC_H_BLANK_INT | REG_LCDC_V_BLANK_INT | REG_LCDC_OAM_INT
    bnez $at, _CHECK_LCDC_STAT_FLAG_1
    andi $at, Param0, REG_LCDC_LYC_INT
    beqz $at, _CHECK_LCDC_STAT_FLAG_0
    nop
    # check if LYC == LY
    read_register_direct $v0, REG_LYC
    beq $v0, TMP3, _CHECK_LCDC_STAT_FLAG_1
    nop

_CHECK_LCDC_STAT_FLAG_0:
    jr $ra
    li $v0, 0

_CHECK_LCDC_STAT_FLAG_1:
    jr $ra
    li $v0, 1
    
    
########################
# loads next stopping point
# and handles the current one
########################

DEQUEUE_STOPPING_POINT:
    addi $sp, $sp, -8
    sw $ra, 0($sp)

    lw $at, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    addi $at, $at, CPU_STATE_STOPPING_POINT_SIZE # move to next stopping point
    sw $at, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add TMP2, $at, CPUState

    lw $at, (CPU_STATE_STOPPING_POINTS)(TMP2)
    srl CycleTo, $at, 8 # save new stopping point
    
    # load previous stopping reason
    lw $at, (CPU_STATE_STOPPING_POINTS - CPU_STATE_STOPPING_POINT_SIZE)(TMP2)
    sw $zero, (CPU_STATE_STOPPING_POINTS - CPU_STATE_STOPPING_POINT_SIZE)(TMP2) # clear next stopping point
    srl TMP4, $at, 8  # Save cycle of current event into TMP4
    andi $at, $at, 0xFF # mask the stopping point type

    sltiu TMP2, $at, (DEQUEUE_STOPPING_POINT_J_TABLE_END - DEQUEUE_STOPPING_POINT_J_TABLE) / 4
    beqz TMP2, HANDLE_DEQUEUE_EXIT

    sll $at, $at, 2 # align jump table to 4 bytes
    la TMP2, DEQUEUE_STOPPING_POINT_J_TABLE
    add $at, TMP2, $at
    lw $at, 0($at)
    jr $at
    nop
.data
DEQUEUE_STOPPING_POINT_J_TABLE: 
    .word HANDLE_DEQUEUE_EXIT, ENTER_MODE_0, ENTER_MODE_1, ENTER_MODE_2, ENTER_MODE_3
    .word HANDLE_DEQUEUE_TIMER_RESET, HANDLE_DEQUEUE_INTERRUPT, HANDLE_DEQUEUE_EXIT
    .word HANDLE_DMA_DEQUEUE, HANDLE_PAUSE_DEQUEUE, HANDLE_SERIAL_FINISH
    .word ENTER_LAST_LINE, HANDLE_STAT_EARLY
DEQUEUE_STOPPING_POINT_J_TABLE_END: 
.text

########################
# Determines the next time a screen event happens
########################

# The following are typical when the display is enabled:
#   Mode 2  2_____2_____2_____2_____2_____2___________________2____
#   Mode 3  _33____33____33____33____33____33__________________3___
#   Mode 0  ___000___000___000___000___000___000________________000
#   Mode 1  ____________________________________11111111111111_____

# Mode 2    Mode 3      Mode 0
# 20        43          51  
# Mode 1 line
# 1140

ENTER_MODE_0:
.if PICTURE
    jal SEND_LINES # local
    nop
.endif
.if 0 # local: there is no picture task to wait for
    # check if ppu is rendering
    lw $at, ST_FLAGS($fp)
    andi $at, $at, RUN_CPU_FLAGS_RENDER
    beqz $at, ENTER_MODE_0_SKIP_WAIT
    nop

    # wait for the ppu running the rsp to
    # catch up
ENTER_MODE_0_WAIT_FOR_MODE_0:
    la TMP2, gCyclesWaitingForMode0
    lw $at, 0(TMP2)
    addi $at, $at, 1
    sw $at, 0(TMP2)

    lw $at, SP_STATUS_REG
    andi $at, $at, MODE_3_FLAG
    bnez $at, ENTER_MODE_0_WAIT_FOR_MODE_0
.endif

ENTER_MODE_0_SKIP_WAIT:
    read_register_direct $at, REG_HDMA5
    andi $at, $at, 0x80
    bnez $at, _ENTER_MODE_0_SKIP_DMA
    nop
    jal GB_DMA_BLOCK
    addi CYCLES_RUN, CYCLES_RUN, 1
_ENTER_MODE_0_SKIP_DMA:
    read_register_direct TMP3, REG_LY
    # load current LCDC status flag
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct Param0, REG_LCDC_STATUS
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_MODE)

    li TMP2, REG_LCDC_STATUS_MODE_0_CYCLES
.if PICTURE # local: phase 3 took this from it
    lui $at, %hi(gPhase3Extra)
    lw $at, %lo(gPhase3Extra)($at)
    sub TMP2, TMP2, $at
.endif
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    beqz $at, _QUEUE_NEXT_MODE_0
    nop
    # in double speed mode screen events take double the number of cycles
    sll TMP2, TMP2, 1 
_QUEUE_NEXT_MODE_0:
    add TMP2, TMP2, TMP4 # relative to the last event
    sll TMP2, TMP2, 8
    li TMP4, CPU_STOPPING_POINT_TYPE_SCREEN_2
    slti $at, TMP3, GB_SCREEN_H-1
    bnez $at, _ENTER_MODE_0_NEXT_MODE
    nop
    li TMP4, CPU_STOPPING_POINT_TYPE_SCREEN_1
_ENTER_MODE_0_NEXT_MODE:
    jal QUEUE_STOPPING_POINT
    add TMP2, TMP2, TMP4
    # local: the interrupt of phase 2 comes a cycle before the line, also at 144 and not at 0. That of phase 0 blocks it
    andi $at, Param0, REG_LCDC_OAM_INT | REG_LCDC_H_BLANK_INT
    xori $at, $at, REG_LCDC_OAM_INT
    bnez $at, _ENTER_MODE_0_FINISH
    srl TMP2, TMP2, 8
    addi TMP2, TMP2, -1
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_STAT_EARLY
_ENTER_MODE_0_FINISH:
    j CHECK_LSTAT_INTERRUPT
    nop

HANDLE_STAT_EARLY: # local
    read_register_direct Param0, REG_LCDC_STATUS
    andi $at, Param0, REG_LCDC_OAM_INT
    beqz $at, _FINISH_DEQUEUE_INTERRUPT
    li $at, 1
    write_register_direct $at, _REG_STAT_EARLY
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct TMP3, REG_LY
    bnez $v0, _FINISH_DEQUEUE_INTERRUPT
    nop
    jal REQUEST_INTERRUPT_EARLY
    li VAL, INTERRUPT_LCD_STAT
    j _FINISH_DEQUEUE_INTERRUPT
    nop

ENTER_MODE_1:
    read_register_direct TMP3, REG_LY
    li $at, GB_SCREEN_H-1
    bne $at, TMP3, _MODE_1_SKIP_V_BLANK
    nop
    # request v blank interrupt
    jal REQUEST_INTERRUPT
    li VAL, INTERRUPT_V_BLANK
    
_MODE_1_SKIP_V_BLANK:
    # load current LCDC status flag
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct Param0, REG_LCDC_STATUS
    # set mode to 1
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_MODE)
    addi Param0, Param0, 1

    # default to loading the stats to the next line
    li TMP2, REG_LCDC_STATUS_MODE_1_CYCLES
    li $v1, CPU_STOPPING_POINT_TYPE_SCREEN_1
    # check if this is the final v blank scanline
    # local: was - 1, which gave a frame 155 lines and let LY reach 154
    slti $at, TMP3, GB_SCREEN_LINES - 2
    bnez $at, _ENTER_MODE_1_NEXT_MODE 
    addi TMP3, TMP3, 1 #increment ly
    # cycle to setting up the last scanline
    li TMP2, REG_LCDC_STATUS_MODE_1_CYCLES - REG_LCDC_STATUS_MODE_LAST_LINE
    li $v1, CPU_STOPPING_POINT_TYPE_SCREEN_FINAL_LINE
_ENTER_MODE_1_NEXT_MODE:
    #check for double speed mode
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    srl $at, $at, 7
    sllv TMP2, TMP2, $at

    # set clocks relative to last event
    add TMP2, TMP2, TMP4
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    add TMP2, TMP2, $v1
    j CHECK_LSTAT_INTERRUPT
    write_register_direct TMP3, REG_LY

ENTER_LAST_LINE:
    read_register_direct TMP3, REG_LY
    # load current LCDC status flag
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct Param0, REG_LCDC_STATUS
    
    # check for double speed mode
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    srl $at, $at, 7
    li TMP2, REG_LCDC_STATUS_MODE_LAST_LINE
    sllv TMP2, TMP2, $at

    li TMP3, 0
    add TMP2, TMP2, TMP4
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_2
    j CHECK_LSTAT_INTERRUPT
    write_register_direct TMP3, REG_LY
    
ENTER_MODE_2:
    # local: the signal to the RSP is gone, libdragon's queue owns SP_STATUS
    read_register_direct TMP3, REG_LY
    # load current LCDC status flag
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct Param0, REG_LCDC_STATUS

    # previous mode can either be 1 or 0
    # if it is 1, then don't increment
    andi $at, Param0, 0x1
    xori $at, $at, 0x1

    # check if this is the start of new frame
    bnez $at, _QUEUE_NEXT_MODE_2_SKIP_STOP
    add TMP3, TMP3, $at

    lbu $at, CPU_STATE_RUN_UNTIL_FRAME(CPUState)
    beqz $at, _QUEUE_NEXT_MODE_2_SKIP_STOP
    nop

    jal REMOVE_STOPPING_POINT
    li Param0, CPU_STOPPING_POINT_TYPE_EXIT
    
    read_register_direct Param0, REG_LCDC_STATUS # reload status into Param0
    li TMP3, 0
    
    sll TMP2, CYCLES_RUN, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_EXIT # signal to stop running cpu
_QUEUE_NEXT_MODE_2_SKIP_STOP:
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_MODE)
    addi Param0, Param0, 2
    
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    srl $at, $at, 7
    li TMP2, REG_LCDC_STATUS_MODE_2_CYCLES
    sllv TMP2, TMP2, $at

    add TMP2, TMP2, TMP4
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_3
    slti $at, TMP3, GB_SCREEN_LINES
    bnez $at, _ENTER_MODE_2_SKIP_SCREEN_START
    nop
    lbu $at, CPU_STATE_RUN_UNTIL_FRAME(CPUState)
    beqz $at, _ENTER_MODE_2_SKIP_SCREEN_START
    li TMP3, 0
    jal REMOVE_STOPPING_POINT
    li Param0, CPU_STOPPING_POINT_TYPE_EXIT
    
    read_register_direct Param0, REG_LCDC_STATUS # reload status into Param0
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_MODE)
    addi Param0, Param0, 2
    li TMP3, 0
    
    sll TMP2, CYCLES_RUN, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_EXIT # signal to stop running cpu
_ENTER_MODE_2_SKIP_SCREEN_START:
    j CHECK_LSTAT_INTERRUPT
    write_register_direct TMP3, REG_LY

ENTER_MODE_3:
    write_register_direct $zero, _REG_STAT_FIRST # local
    read_register_direct TMP3, REG_LY
.if PICTURE
    jal RECORD_LINE # local
    nop
.endif
    # load current LCDC status flag
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct Param0, REG_LCDC_STATUS
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_MODE)
    addi Param0, Param0, 3
    li TMP2, REG_LCDC_STATUS_MODE_3_CYCLES
.if PICTURE # local: sprites and scrolling make it longer
    lui $at, %hi(gPhase3Extra)
    lw $at, %lo(gPhase3Extra)($at)
    add TMP2, TMP2, $at
.endif
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    beqz $at, _QUEUE_NEXT_MODE_3
    nop
    sll TMP2, TMP2, 1
_QUEUE_NEXT_MODE_3:
    add TMP2, TMP2, TMP4
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_0
    j CHECK_LSTAT_INTERRUPT
    nop

CHECK_LSTAT_INTERRUPT:
    read_register_direct $at, _REG_STAT_EARLY # local
    or $v0, $v0, $at
    write_register_direct $zero, _REG_STAT_EARLY
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_LYC)
    read_register_direct $at, REG_LYC
    bne TMP3, $at, _CHECK_LSTAT_INTERRUPT_CHECK_RISING
    nop
    ori Param0, Param0, REG_LCDC_STATUS_LYC
_CHECK_LSTAT_INTERRUPT_CHECK_RISING:
    write_register_direct Param0, REG_LCDC_STATUS
    jal CHECK_LCDC_STAT_FLAG
    move $v1, $v0
    slt $at, $v1, $v0 # if previous stat < current state then trigger interrupt
    beqz $at, CHECK_LSTAT_INTERRUPT_SKIP_INTERRUPT
    nop
    # request interrupt
    jal REQUEST_INTERRUPT
    li VAL, INTERRUPT_LCD_STAT
CHECK_LSTAT_INTERRUPT_SKIP_INTERRUPT:
    j _FINISH_DEQUEUE_INTERRUPT
    nop

HANDLE_DEQUEUE_TIMER_RESET:
    jal TIMER_LOAD_LATE # local
    nop

    jal CALCULATE_NEXT_TIMER_INTERRUPT
    nop

    jal REQUEST_INTERRUPT
    li VAL, INTERRUPTS_TIMER

    j _FINISH_DEQUEUE_INTERRUPT
    nop

HANDLE_DEQUEUE_INTERRUPT:
    # first check if interrupts are enabled
    lbu $at, CPU_STATE_INTERRUPTS(CPUState)
    beqz $at, _FINISH_DEQUEUE_INTERRUPT
    # local: one that was requested during EI waits for the instruction after it, too
    lui $at, %hi(gEnableEnd)
    lw $at, %lo(gEnableEnd)($at)
    bne $at, CYCLES_RUN, _HANDLE_DEQUEUE_INTERRUPT_ENABLED
    addi TMP2, CYCLES_RUN, 1
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_INTERRUPT
    j _FINISH_DEQUEUE_INTERRUPT
    nop
_HANDLE_DEQUEUE_INTERRUPT_ENABLED:
    # see if any individual interrupts have been triggered
    read_register_direct $at, REG_INTERRUPTS_REQUESTED
    read_register_direct TMP2, REG_INTERRUPTS_ENABLED
    and $at, TMP2, $at
    beqz $at, _FINISH_DEQUEUE_INTERRUPT
    nop

    andi TMP2, $at, INTERRUPTS_V_BLANK
    bnez TMP2, _HANDLE_DEQUEUE_INTERRUPT_SAVE
    li ADDR, 0x40 # load the base address for interrupt jumps
    
    andi TMP2, $at, INTERRUPTS_LCDC
    bnez TMP2, _HANDLE_DEQUEUE_INTERRUPT_SAVE
    li ADDR, 0x48 # load the base address for interrupt jumps
    
    andi TMP2, $at, INTERRUPTS_TIMER
    bnez TMP2, _HANDLE_DEQUEUE_INTERRUPT_SAVE
    li ADDR, 0x50 # load the base address for interrupt jumps
    
    andi TMP2, $at, INTERRUPTS_SERIAL
    bnez TMP2, _HANDLE_DEQUEUE_INTERRUPT_SAVE
    li ADDR, 0x58 # load the base address for interrupt jumps
    
    andi TMP2, $at, INTERRUPTS_INPUT
    bnez TMP2, _HANDLE_DEQUEUE_INTERRUPT_SAVE
    li ADDR, 0x60 # load the base address for interrupt jumps
    
    j _FINISH_DEQUEUE_INTERRUPT
    nop

_HANDLE_DEQUEUE_INTERRUPT_SAVE:
    # clear requested interrupt
    xori $at, TMP2, 0xFF
    read_register_direct TMP2, REG_INTERRUPTS_REQUESTED
    and TMP2, TMP2, $at
    write_register_direct TMP2, REG_INTERRUPTS_REQUESTED

    sb $zero, CPU_STATE_INTERRUPTS(CPUState) # disable interrupts
    sb $zero, CPU_STATE_STOP_REASON(CPUState) # wake up from stop/halt

    addi CYCLES_RUN, CYCLES_RUN, CYCLES_PER_INSTR * 5 # update cycles run
    
    addi GB_SP, GB_SP, -2 # reserve space in stack
    andi GB_SP, GB_SP, 0xFFFF
    # local: with an interrupt waiting at the end of HALT, the CPU comes back to HALT
    lui $at, %hi(gHaltEnd)
    lw $at, %lo(gHaltEnd)($at)
    addi $at, $at, CYCLES_PER_INSTR * 5
    xor $at, $at, CYCLES_RUN
    sltiu $at, $at, 1
    sub VAL, GB_PC, $at # set current PC to be saved
    andi VAL, VAL, 0xFFFF
    jal SET_GB_PC
    move Param0, ADDR # set the new PC
    jal GB_DO_WRITE_16_CALL
    move ADDR, GB_SP # set the write address
    j _FINISH_DEQUEUE_INTERRUPT
    nop
    
HANDLE_DEQUEUE_EXIT:
    j GB_BREAK_LOOP
    addi $sp, $sp, 8

HANDLE_DMA_DEQUEUE:
    read_register16_direct TMP3, _REG_DMA_LAST_CYCLE
    read_register_direct Param0, _REG_DMA_CURRENT

    sub TMP3, CYCLES_RUN, TMP3 # cycles run since last DMA
    andi TMP3, TMP3, 0xFFFF
    add TMP3, Param0, TMP3

    slti $at, TMP3, SPRITE_COUNT * SPRITE_SIZE
    bnez $at, _HANDLE_DMA_DEQUEUE_QUEUE_NEXT
    nop
    write_register_direct $zero, _REG_DMA_CURRENT
    write_register16_direct $zero, _REG_DMA_LAST_CYCLE
    j _HANDLE_DMA_DEQUEUE_LOOP
    li TMP3, SPRITE_COUNT * SPRITE_SIZE
_HANDLE_DMA_DEQUEUE_QUEUE_NEXT:
    addi TMP2, CYCLES_RUN, CYCLES_PER_INSTR
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_DMA
    write_register_direct TMP3, _REG_DMA_CURRENT
    write_register16_direct CYCLES_RUN, _REG_DMA_LAST_CYCLE
_HANDLE_DMA_DEQUEUE_LOOP:
    beq Param0, TMP3, _FINISH_DEQUEUE_INTERRUPT
    read_register_direct ADDR, REG_DMA
    sll ADDR, ADDR, 8
    jal GB_DO_READ
    add ADDR, ADDR, Param0
    addi ADDR, Param0, MM_REGISTER_START
    andi ADDR, ADDR, 0xFFFF
    jal GB_DO_WRITE_CALL
    move VAL, $v0
    j _HANDLE_DMA_DEQUEUE_LOOP
    addi Param0, Param0, 1

# local: the CPU stands still for 32,770 cycles after a change of speed, unless an interrupt waits
GB_SPEED_PAUSE:
    read_register_direct $at, REG_INTERRUPTS_REQUESTED
    read_register_direct TMP2, REG_INTERRUPTS_ENABLED
    and $at, $at, TMP2
    andi $at, $at, 0x1F
    bnez $at, DECODE_NEXT
    li $at, STOP_REASON_PAUSE
    sb $at, CPU_STATE_STOP_REASON(CPUState)
    jal REMOVE_STOPPING_POINT # an interrupt may have ended an earlier pause
    li Param0, CPU_STOPPING_POINT_TYPE_PAUSE
    li TMP2, 32770
    add TMP2, TMP2, CYCLES_RUN
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_PAUSE
    j GB_SIMULATE_HALTED
    nop

HANDLE_PAUSE_DEQUEUE:
    lbu $at, CPU_STATE_STOP_REASON(CPUState)
    addi $at, $at, -STOP_REASON_PAUSE
    bnez $at, _FINISH_DEQUEUE_INTERRUPT
    nop
    j _FINISH_DEQUEUE_INTERRUPT
    sb $zero, CPU_STATE_STOP_REASON(CPUState)

HANDLE_SERIAL_FINISH:
    jal REQUEST_INTERRUPT
    li VAL, INTERRUPT_SERIAL
    
    read_register_direct $at, REG_SERIAL
    andi $at, $at, 0x7F
    write_register_direct $at, REG_SERIAL

    li $at, 0xFF
    j _FINISH_DEQUEUE_INTERRUPT
    write_register_direct $at, REG_SERIAL_DATA
    
_FINISH_DEQUEUE_INTERRUPT:
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8


########################
# $a2 is CycleTo and since it is 
# updated at the end of the function
# it is used as a temporary variable
########################

QUEUE_STOPPING_POINT:
    addi $sp, $sp, -8
    sw TMP3, 0($sp)
    lw $a2, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add $a2, $a2, CPUState
_QUEUE_STOPPING_POINT_CHECK_NEXT:
    # check if at end of loop
    addi $at, CPUState, CPU_STATE_STOPPING_POINT_SIZE * CPU_STATE_STOPPING_POINT_MAX_COUNT
    beq $at, $a2, _QUEUE_STOPPING_POINT_SET
    nop
    # check if found insertion point
    lw TMP3, CPU_STATE_STOPPING_POINTS($a2)
    sltu $at, TMP2, TMP3
    bnez $at, _QUEUE_STOPPING_POINT_SET
    nop
    sw TMP3, (CPU_STATE_STOPPING_POINTS-CPU_STATE_STOPPING_POINT_SIZE)($a2) # move current element back one slot
    j _QUEUE_STOPPING_POINT_CHECK_NEXT
    addi $a2, $a2, CPU_STATE_STOPPING_POINT_SIZE
_QUEUE_STOPPING_POINT_SET:
    sw TMP2, (CPU_STATE_STOPPING_POINTS-CPU_STATE_STOPPING_POINT_SIZE)($a2) # save new stopping point
    lw $a2, CPU_STATE_NEXT_STOPPING_POINT(CPUState) # 
    addi $a2, $a2, -CPU_STATE_STOPPING_POINT_SIZE
    sw $a2, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add $a2, $a2, CPUState
    
    lw CycleTo, CPU_STATE_STOPPING_POINTS($a2)
    srl CycleTo, CycleTo, 8 # timer is stored in the upper 24 bits

    lw TMP3, 0($sp)
    jr $ra
    addi $sp, $sp, 8

READ_NEXT_STOPPING_POINT:
    lw CycleTo, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add CycleTo, CycleTo, CPUState
    lw CycleTo, CPU_STATE_STOPPING_POINTS(CPUState)
    jr $ra
    srl CycleTo, CycleTo, 8 # timer is stored in the upper 24 bits

#######################

REMOVE_STOPPING_POINT:
    # load read and write head
    addi TMP2, CPUState, CPU_STATE_STOPPING_POINTS + (CPU_STATE_STOPPING_POINT_MAX_COUNT - 1) * CPU_STATE_STOPPING_POINT_SIZE
    addi TMP3, CPUState, CPU_STATE_STOPPING_POINTS + (CPU_STATE_STOPPING_POINT_MAX_COUNT - 1) * CPU_STATE_STOPPING_POINT_SIZE
_REMOVE_STOPPING_POINT_NEXT:
    addi $at, CPUState, CPU_STATE_STOPPING_POINTS - CPU_STATE_STOPPING_POINT_SIZE
    # check if end has been reached
    beq $at, TMP3, _REMOVE_STOPPING_POINT_END
    lw $at, 0(TMP3)
    # check if empty stopping point has been reached
    beqz $at, _REMOVE_STOPPING_POINT_END
    andi $at, $at, 0xFF
    # check if this element should be removed
    beq $at, Param0, _REMOVE_STOPPING_POINT_SKIP
    nop
_REMOVE_STOPPING_POINT_KEEP:
    lw $at, 0(TMP3)
    sw $at, 0(TMP2)
    addi TMP3, TMP3, -CPU_STATE_STOPPING_POINT_SIZE
    j _REMOVE_STOPPING_POINT_NEXT
    addi TMP2, TMP2, -CPU_STATE_STOPPING_POINT_SIZE
_REMOVE_STOPPING_POINT_SKIP:
    j _REMOVE_STOPPING_POINT_NEXT
    addi TMP3, TMP3, -CPU_STATE_STOPPING_POINT_SIZE
_REMOVE_STOPPING_POINT_END:
    sub $at, TMP2, CPUState
    addi $at, $at, CPU_STATE_STOPPING_POINT_SIZE-CPU_STATE_STOPPING_POINTS
    sw $at, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    # local: the next one counts from now on. It would come too early if the one that is gone was due first
    add $at, $at, CPUState
    lw CycleTo, CPU_STATE_STOPPING_POINTS($at)
    srl CycleTo, CycleTo, 8
_REMOVE_STOPPING_POINT_ZERO_LOOP:
    beq TMP2, TMP3, _REMOVE_STOPPING_POINT_EXIT
    addi TMP2, TMP2, -CPU_STATE_STOPPING_POINT_SIZE 
    j _REMOVE_STOPPING_POINT_ZERO_LOOP
    sw $zero, CPU_STATE_STOPPING_POINT_SIZE(TMP2)
_REMOVE_STOPPING_POINT_EXIT:
    jr $ra
    nop

CHECK_FOR_SPEED_SWITCH:
    read_register_direct TMP2, REG_KEY1
    andi $at, TMP2, REG_KEY1_PREPARE_SWITCH
    bnez $at, _DO_SPEED_SWITCH
    nop
    jr $ra
    li $v0, 0

_DO_SPEED_SWITCH:
    # local: the clock of the sound goes on from where it is
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal GB_CALC_UNSCALED_CLOCKS
    nop
    sw $v0, 4($sp)
    read_register_direct TMP2, REG_KEY1
    andi TMP2, TMP2, %lo(~REG_KEY1_PREPARE_SWITCH)
    xori TMP2, TMP2, REG_KEY1_CURRENT_SPEED
    jal GB_CALC_UNSCALED_CLOCKS
    write_register_direct TMP2, REG_KEY1
    lw $at, 4($sp)
    sub $at, $at, $v0
    lw $v0, CPU_STATE_UNSCALED_CYCLES_RUN(CPUState)
    add $at, $at, $v0
    sw $at, CPU_STATE_UNSCALED_CYCLES_RUN(CPUState)

    # local: the rest of this phase of the picture takes twice as many cycles now, or half
    lw $v1, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add $v1, $v1, CPUState
_DO_SPEED_SWITCH_SEARCH:
    addi $at, CPUState, CPU_STATE_STOPPING_POINT_SIZE * CPU_STATE_STOPPING_POINT_MAX_COUNT
    beq $v1, $at, _DO_SPEED_SWITCH_DIV # the LCD is off
    lw $v0, CPU_STATE_STOPPING_POINTS($v1)
    andi Param0, $v0, 0xFF
    addi $at, Param0, -CPU_STOPPING_POINT_TYPE_SCREEN_0
    sltiu $at, $at, CPU_STOPPING_POINT_TYPE_SCREEN_3 - CPU_STOPPING_POINT_TYPE_SCREEN_0 + 1
    bnez $at, _DO_SPEED_SWITCH_SCREEN
    xori $at, Param0, CPU_STOPPING_POINT_TYPE_SCREEN_FINAL_LINE
    bnez $at, _DO_SPEED_SWITCH_SEARCH
    addi $v1, $v1, CPU_STATE_STOPPING_POINT_SIZE
_DO_SPEED_SWITCH_SCREEN:
    jal REMOVE_STOPPING_POINT
    nop
    srl $v0, $v0, 8
    sub $v0, $v0, CYCLES_RUN
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    bnez $at, _DO_SPEED_SWITCH_QUEUE
    sll TMP2, $v0, 1
    sra TMP2, $v0, 1
_DO_SPEED_SWITCH_QUEUE:
    addi TMP2, TMP2, -2 # as measured in SameBoy, and DIV starts 2 later
    add TMP2, TMP2, CYCLES_RUN
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    add TMP2, TMP2, Param0
_DO_SPEED_SWITCH_DIV: # local: STOP starts DIV again
    sw CYCLES_RUN, 4($sp)
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    bnez $at, _DO_SPEED_SWITCH_DIV_WRITE
    addi CYCLES_RUN, CYCLES_RUN, 2
    addi CYCLES_RUN, CYCLES_RUN, -3 # measured too: back at normal speed it starts 1 earlier
_DO_SPEED_SWITCH_DIV_WRITE:
    li ADDR, REG_DIV
    jal _GB_WRITE_REG_DIV
    li VAL, 0
    lw CYCLES_RUN, 4($sp)
    lw $ra, 0($sp)
    addi $sp, $sp, 8
    jr $ra
    li $v0, 1
