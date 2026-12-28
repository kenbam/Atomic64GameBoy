
.data
registerWriteTable:
    # FF00
    .word _GB_WRITE_REG_JOYP        # REG_JOYP
    .word _GB_WRITE_REGISTER        # REG_SERIAL_DATA
    .word  _GB_WRITE_REG_SERIAL     # REG_SERIAL
    .word  GB_DO_WRITE_NOP          

    # FF04
    .word _GB_WRITE_REG_DIV         # REG_DIV
    .word _GB_WRITE_REG_TIMA        # REG_TIMA
    .word _GB_WRITE_REG_TMA         # REG_TMA
    .word _GB_WRITE_REG_TAC         # REG_TAC

    # FF08
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF0C
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word _GB_WRITE_REG_INT_REQ     # REG_INTERRUPTS_REQUESTED

    # FF10
    .word _GB_SET_SOUND_REGISTER    # REG_NR10
    .word _GB_SET_SOUND_REGISTER    # REG_NR11
    .word _GB_SET_SOUND_REGISTER    # REG_NR12
    .word _GB_SET_SOUND_REGISTER    # REG_NR13

    # FF14
    .word _GB_SET_SOUND_REGISTER    # REG_NR14
    .word GB_DO_WRITE_NOP
    .word _GB_SET_SOUND_REGISTER    # REG_NR21
    .word _GB_SET_SOUND_REGISTER    # REG_NR22

    # FF18
    .word _GB_SET_SOUND_REGISTER    # REG_NR23
    .word _GB_SET_SOUND_REGISTER    # REG_NR24
    .word _GB_SET_SOUND_REGISTER    # REG_NR30
    .word _GB_SET_SOUND_REGISTER    # REG_NR31

    # FF1C
    .word _GB_SET_SOUND_REGISTER    # REG_NR32
    .word _GB_SET_SOUND_REGISTER    # REG_NR33
    .word _GB_SET_SOUND_REGISTER    # REG_NR34
    .word GB_DO_WRITE_NOP
    
    # FF20
    .word _GB_SET_SOUND_REGISTER    # REG_NR41
    .word _GB_SET_SOUND_REGISTER    # REG_NR42
    .word _GB_SET_SOUND_REGISTER    # REG_NR43
    .word _GB_SET_SOUND_REGISTER    # REG_NR44

    # FF24
    .word _GB_SET_SOUND_REGISTER  # REG_NR50
    .word _GB_SET_SOUND_REGISTER  # REG_NR51
    .word _GB_SET_SOUND_REGISTER     # REG_NR52
    .word GB_DO_WRITE_NOP

    # FF28
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF2C
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF30
    .word _GB_SET_SOUND_REGISTER        # Wave Pattern RAM
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER

    # FF34
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER

    # FF38
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER

    # FF3C
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER
    .word _GB_SET_SOUND_REGISTER

    # FF40
    .word _GB_WRITE_REG_LCDC        # REG_LCDC
    .word _GB_WRITE_REG_LCDC_STATUS # REG_LCDC_STATUS
    .word _GB_WRITE_SCROLL          # REG_SCY
    .word _GB_WRITE_SCROLL          # REG_SCX

    # FF44
    .word GB_DO_WRITE_NOP           # REG_LY
    .word _GB_WRITE_REG_LCY         # REG_LYC
    .word _GB_WRITE_DMA             # REG_DMA
    .word _GB_WRITE_BGP             # REG_BGP

    # FF48
    .word _GB_WRITE_OBP0            # REG_OBP0
    .word _GB_WRITE_OBP1            # REG_OBP1
    .word _GB_WRITE_REGISTER        # REG_WY
    .word _GB_WRITE_REGISTER        # REG_WX

    # FF4C
    .word GB_DO_WRITE_NOP           
    .word _GB_SPEED_KEY1            # REG_KEY1
    .word GB_DO_WRITE_NOP
    .word _GB_WRITE_VBK             # REG_VBK

    # FF50
    .word _GB_WRITE_REG_UNLOAD_BIOS # REG_UNLOAD_BIOS
    .word _GB_WRITE_MASKED_HDMA1    # REG_HDMA1
    .word _GB_WRITE_MASKED_HDMA2    # REG_HDMA2
    .word _GB_WRITE_MASKED_HDMA3    # REG_HDMA3

    # FF54
    .word _GB_WRITE_MASKED_HDMA4    # REG_HDMA4
    .word _GB_START_DMA             # REG_HDMA5
    .word _GB_WRITE_REG_INFRARED
    .word GB_DO_WRITE_NOP

    # FF58
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF5C
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF60
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF64
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF68
    .word _GB_WRITE_PALLETE_ADDR_0  # REG_BCPS
    .word _GB_WRITE_PALETTE_0       # REG_BCPD
    .word _GB_WRITE_PALLETE_ADDR_1  # REG_OCPS
    .word _GB_WRITE_PALETTE_1       # REG_OCPD

    # FF6C
    .word _GB_WRITE_REGISTER
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF70
    .word _GB_WRITE_SVBK            # REG_SVBK
    .word GB_DO_WRITE_NOP
    .word _GB_WRITE_REGISTER
    .word _GB_WRITE_REGISTER

    # FF74
    .word _GB_WRITE_REGISTER
    .word _GB_WRITE_REGISTER
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    
    # FF78
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

    # FF7C
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP
    .word GB_DO_WRITE_NOP

.text


_GB_BASIC_REGISTER_WRITE:
    li $at, REG_INTERRUPTS_ENABLED
    beq $at, ADDR,_GB_WRITE_INTERRUPTS_ENABLED
    nop
_GB_WRITE_REGISTER:
    li $at, MEMORY_MISC_START-MM_REGISTER_START
    add ADDR, $at, ADDR # ADDR relative to MISC memory
    add ADDR, Memory, ADDR # Relative to memory
    jr $ra
    sb VAL, 0(ADDR)


.if !PICTURE
_GB_WRITE_SCROLL:
    j _GB_WRITE_REGISTER
    nop
.endif

_GB_WRITE_INTERRUPTS_ENABLED:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal CHECK_FOR_INTERRUPT # check if an interrupt should be called
    write_register_direct VAL, REG_INTERRUPTS_ENABLED # set requested interrupts
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8


########################

_GB_WRITE_REG_JOYP:
    ori VAL, VAL, 0xCF # set all buttons to high, local: and the two bits without a use
    andi $at, VAL, 0x10
    bnez $at, _GB_WRITE_REG_JOYP_NEXT
    read_register_direct TMP2, _REG_JOYSTATE
    ori $at, TMP2, 0xF0
    and VAL, VAL, $at # mask some bits low
_GB_WRITE_REG_JOYP_NEXT:
    andi $at, VAL, 0x20
    bnez $at, _GB_WRITE_REG_JOYP_FINISH
    srl $at, TMP2, 4
    ori $at, $at, 0xF0
    and VAL, VAL, $at # mask some bits low
_GB_WRITE_REG_JOYP_FINISH:
    read_register_direct $at, REG_JOYP
    write_register_direct VAL, REG_JOYP
    # local: a line that falls asks for an interrupt
    nor TMP2, VAL, $zero
    and $at, $at, TMP2
    andi $at, $at, 0xF
    bnez $at, REQUEST_INTERRUPT
    li VAL, INTERRUPT_JOYPAD
    jr $ra
    nop

_GB_WRITE_REG_INFRARED: # local: a read shows no light
    j _GB_WRITE_REGISTER
    andi VAL, VAL, 0xC1

_GB_WRITE_REG_SERIAL:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal REMOVE_STOPPING_POINT # local: a write without a start ends a transfer too
    li Param0, CPU_STOPPING_POINT_SERIAL_RECIEVE
    andi $at, VAL, REG_SERIAL_TRANSFER
    beqz $at, _GB_WRITE_REG_SERIAL_END
    andi $at, VAL, REG_SERIAL_CLOCK
    beqz $at, _GB_WRITE_REG_SERIAL_END

    # local: the clock comes from DIV, so the first of its 16 edges is up to 64 cycles away, or 2 of the fast ones
    li TMP2, 1024
    lbu $at, CPU_STATE_GBC(CPUState)
    beqz $at, _GB_WRITE_REG_SERIAL_SCHEDULE
    andi $at, VAL, REG_SERIAL_SPEED
    beqz $at, _GB_WRITE_REG_SERIAL_SCHEDULE
    nop
    li TMP2, 32
_GB_WRITE_REG_SERIAL_SCHEDULE:
    read_register16_direct $at, _REG_DIV_OFFSET
    srl $at, $at, 2
    add $at, $at, CYCLES_RUN
    srl Param0, TMP2, 4
    addi Param0, Param0, -1
    and $at, $at, Param0
    sub TMP2, TMP2, $at
    addi TMP2, TMP2, -1 # the write is in the last cycle
    add TMP2, TMP2, CYCLES_RUN
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_SERIAL_RECIEVE
_GB_WRITE_REG_SERIAL_END:
    lbu $at, CPU_STATE_GBC(CPUState)
    bnez $at, _GB_WRITE_REG_SERIAL_KEEP
    ori VAL, VAL, 0x7C # local: no use, always set
    ori VAL, VAL, REG_SERIAL_SPEED # nor has the speed on a Game Boy
_GB_WRITE_REG_SERIAL_KEEP:
    write_register_direct VAL, REG_SERIAL
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8

    
.section .gnu.linkonce.t.cold, "ax", @progbits # local: kept apart, see the end of cpu.s
.balign 4
_GB_WRITE_REG_DIV:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal _GB_SET_SOUND_REGISTER # local: DIV is the clock of the envelopes
    nop

    jal TIMER_STOP
    nop
    # local: the bit that counts goes low. If it was high, that is a step
    read_register_direct Param0, REG_TAC
    andi $at, Param0, REG_TAC_STOP_BIT
    beqz $at, _GB_WRITE_REG_DIV_RESET
    nop
    jal TIMER_BIT
    nop
    beqz $v0, _GB_WRITE_REG_DIV_RESET
    nop
    jal TIMER_STEP
    nop
_GB_WRITE_REG_DIV_RESET:

    # DIV = (((CYCLES_RUN << 2) + _REG_DIV_OFFSET) >> 8) & 0xFF
    # _REG_DIV_OFFSET = -(CYCLES_RUN << 2) & 0xFFFF
    sll $at, CYCLES_RUN, 2
    sub $at, $zero, $at
    write_register16_direct $at, _REG_DIV_OFFSET
    lw $ra, 0($sp)
    j CALCULATE_NEXT_TIMER_INTERRUPT
    addi $sp, $sp, 8
    
_GB_WRITE_REG_TIMA:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    lw $at, CPU_STATE_NEXT_TIMER(CPUState)
    addi $at, $at, 1
    jal TIMER_STOP
    sw $at, 4($sp)
    lw $at, 4($sp)
    beq $at, CYCLES_RUN, _GB_WRITE_REG_TIMA_LATE # local: TIMA has just been loaded from TMA, the write is lost
    nop
    write_register_direct VAL, REG_TIMA
_GB_WRITE_REG_TIMA_LATE:
    lw $ra, 0($sp)
    j CALCULATE_NEXT_TIMER_INTERRUPT
    addi $sp, $sp, 8
    
_GB_WRITE_REG_TMA:
    # local: an overflow two or more cycles ago has loaded the old value
    lw $at, CPU_STATE_NEXT_TIMER(CPUState)
    addi TMP2, CYCLES_RUN, -1
    sltu $at, $at, TMP2
    bnez $at, _GB_WRITE_REG_TMA_DUE
    nop
    jr $ra
    write_register_direct VAL, REG_TMA
_GB_WRITE_REG_TMA_DUE:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal TIMER_STOP
    nop
    write_register_direct VAL, REG_TMA
    lw $ra, 0($sp)
    j CALCULATE_NEXT_TIMER_INTERRUPT
    addi $sp, $sp, 8

_GB_WRITE_REG_TAC:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal TIMER_STOP
    nop
    # local: a step if the bit that counts was high and the new one is low, or the timer is off now
    read_register_direct Param0, REG_TAC
    andi $at, Param0, REG_TAC_STOP_BIT
    beqz $at, _GB_WRITE_REG_TAC_SET
    nop
    jal TIMER_BIT
    nop
    beqz $v0, _GB_WRITE_REG_TAC_SET
    andi $at, VAL, REG_TAC_STOP_BIT
    beqz $at, _GB_WRITE_REG_TAC_STEP
    nop
    jal TIMER_BIT
    move Param0, VAL
    bnez $v0, _GB_WRITE_REG_TAC_SET
    nop
_GB_WRITE_REG_TAC_STEP:
    jal TIMER_STEP
    nop
_GB_WRITE_REG_TAC_SET:
    write_register_direct VAL, REG_TAC
    lw $ra, 0($sp)
    j CALCULATE_NEXT_TIMER_INTERRUPT
    addi $sp, $sp, 8

# local: takes the overflow out of the queue and brings TIMA up to date. One that is due already happens first
TIMER_STOP:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    lw $at, CPU_STATE_NEXT_TIMER(CPUState)
    sltu $at, CYCLES_RUN, $at
    beqz $at, _TIMER_STOP_DUE
    nop
    jal CALCULATE_TIMA_VALUE
    nop
    b _TIMER_STOP_REMOVE
    nop
_TIMER_STOP_DUE:
    jal TIMER_LOAD_LATE
    nop
    jal TIMER_REQUEST
    nop
_TIMER_STOP_REMOVE:
    jal REMOVE_STOPPING_POINT
    li Param0, CPU_STOPPING_POINT_TYPE_TIMER_RESET
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8

# local: TIMA started from TMA at the overflow and may have counted since, during a long instruction
TIMER_LOAD_LATE:
    read_register_direct $at, REG_TAC
    addi $at, $at, -1
    andi $at, $at, REG_TAC_CLOCK_SELECT
    addi $at, $at, 1
    sll $at, $at, 1
    lw TMP2, CPU_STATE_NEXT_TIMER(CPUState)
    sub TMP2, CYCLES_RUN, TMP2
    srlv TMP2, TMP2, $at
    read_register_direct TMP3, REG_TMA
    add TMP2, TMP2, TMP3
    addi TMP3, TMP3, -0x100
_TIMER_LOAD_LATE_AGAIN:
    sltiu $at, TMP2, 0x100
    bnez $at, _TIMER_LOAD_LATE_END
    nop
    j _TIMER_LOAD_LATE_AGAIN
    add TMP2, TMP2, TMP3
_TIMER_LOAD_LATE_END:
    jr $ra
    write_register_direct TMP2, REG_TIMA

# local: the bit of the clock that makes TIMA count with TAC in Param0. Result in $v0
TIMER_BIT:
    addi $at, Param0, -1
    andi $at, $at, REG_TAC_CLOCK_SELECT
    sll $at, $at, 1
    addi $at, $at, 3
    read_register16_direct TMP2, _REG_DIV_OFFSET
    sll $v0, CYCLES_RUN, 2
    add $v0, $v0, TMP2
    srlv $v0, $v0, $at
    jr $ra
    andi $v0, $v0, 1

# local: TIMA counts one, maybe over the end
TIMER_STEP:
    read_register_direct $at, REG_TIMA
    addi $at, $at, 1
    andi $at, $at, 0xFF
    beqz $at, _TIMER_STEP_LOAD
    nop
    jr $ra
    write_register_direct $at, REG_TIMA
_TIMER_STEP_LOAD:
    read_register_direct $at, REG_TMA
    write_register_direct $at, REG_TIMA
TIMER_REQUEST:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    sw VAL, 4($sp)
    jal REQUEST_INTERRUPT
    li VAL, INTERRUPTS_TIMER
    lw VAL, 4($sp)
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8
.text

_GB_WRITE_REG_INT_REQ:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    ori VAL, VAL, 0xE0 # upper 3 bits are always 1
    jal CHECK_FOR_INTERRUPT # check if an interrupt should be called
    write_register_direct VAL, REG_INTERRUPTS_REQUESTED # set requested interrupts
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8


############################

_GB_SYNC_AUDIO: # local: the sound is ours, see _sound.s
    j SYNC_SOUND
    nop

############################

_GB_WRITE_REG_LCDC:
    read_register_direct $at, REG_LCDC
    xor $at, VAL, $at
    andi $at, $at, REG_LCDC_LCD_ENABLE
    beqz $at, _GB_WRITE_REG_LCDC_WRITE # if the LCD status didn't change do nothing
    andi $at, VAL, REG_LCDC_LCD_ENABLE
    addi $sp, $sp, -8
    beqz $at, _GB_WRITE_REG_LCDC_OFF
    sw $ra, 0($sp)

_GB_WRITE_REG_LCDC_ON:
.if PICTURE # local: the first picture after this stays white
    la TMP2, gLinesRecorded
    sw TMP2, 12(TMP2)
.endif

    # local: the first line has no phase 2. It shows phase 0 there, but only LYC can request an interrupt
    write_register_direct $zero, REG_LY
    read_register_direct Param0, REG_LCDC_STATUS
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_LYC)
    ori Param0, Param0, REG_LCDC_STATUS_MODE_3
    li $at, REG_LCDC_STATUS_MODE_3
    write_register_direct $at, _REG_STAT_FIRST
    read_register_direct $at, REG_LYC
    bnez $at, _GB_WRITE_REG_LCDC_ON_QUEUE
    write_register_direct Param0, REG_LCDC_STATUS
    ori Param0, Param0, REG_LCDC_STATUS_LYC
    write_register_direct Param0, REG_LCDC_STATUS
    andi $at, Param0, REG_LCDC_LYC_INT
    beqz $at, _GB_WRITE_REG_LCDC_ON_QUEUE
    nop
    read_register_direct $at, _REG_STAT_LINE
    bnez $at, _GB_WRITE_REG_LCDC_ON_QUEUE
    nop
    sw VAL, 4($sp)
    jal REQUEST_INTERRUPT
    li VAL, INTERRUPT_LCD_STAT
    lw VAL, 4($sp)
_GB_WRITE_REG_LCDC_ON_QUEUE:
    # it is a cycle shorter, or two of the fast ones
    read_register_direct $at, REG_KEY1
    srl $at, $at, 7
    li TMP2, REG_LCDC_STATUS_MODE_2_CYCLES - 1
    sllv TMP2, TMP2, $at
    add TMP2, TMP2, CYCLES_RUN
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_3

    lw $ra, 0($sp)
    j _GB_WRITE_REG_LCDC_WRITE
    addi $sp, $sp, 8 

_GB_WRITE_REG_LCDC_OFF:
    # local: the interrupt line and the bit of LYC stay as they are until it's turned on
    read_register_direct Param0, REG_LCDC_STATUS
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct TMP3, REG_LY
    write_register_direct $v0, _REG_STAT_LINE
    write_register_direct $zero, _REG_STAT_FIRST
    andi $at, Param0, %lo(~REG_LCDC_STATUS_MODE)
    write_register_direct $at, REG_LCDC_STATUS
    write_register_direct $zero, REG_LY # set LY to 0
    jal REMOVE_STOPPING_POINT # update stopping point
    li Param0, CPU_STOPPING_POINT_TYPE_SCREEN_0
    jal REMOVE_STOPPING_POINT # update stopping point
    li Param0, CPU_STOPPING_POINT_TYPE_SCREEN_1
    jal REMOVE_STOPPING_POINT # update stopping point
    li Param0, CPU_STOPPING_POINT_TYPE_SCREEN_2
    jal REMOVE_STOPPING_POINT # update stopping point
    li Param0, CPU_STOPPING_POINT_TYPE_SCREEN_3
    jal REMOVE_STOPPING_POINT # update stopping point
    li Param0, CPU_STOPPING_POINT_TYPE_SCREEN_FINAL_LINE
    jal REMOVE_STOPPING_POINT # local
    li Param0, CPU_STOPPING_POINT_TYPE_STAT_EARLY
    write_register_direct $zero, _REG_STAT_EARLY
    lw $ra, 0($sp)
    addi $sp, $sp, 8 
_GB_WRITE_REG_LCDC_WRITE:
    jr $ra
    write_register_direct VAL, REG_LCDC
    
############################

_GB_WRITE_REG_LCDC_STATUS:
    read_register_direct $at, REG_LCDC
    andi $at, $at, REG_LCDC_LCD_ENABLE
    beqz $at, _GB_WRITE_REG_LCDC_STATUS_OFF
    read_register_direct Param0, REG_LCDC_STATUS
    addi $sp, $sp, -8
    sw $ra, 0($sp)

    jal CHECK_LCDC_STAT_FLAG
    read_register_direct TMP3, REG_LY

    # local: on a Game Boy all interrupts of STAT are on for a moment during the write, except the one of phase 2
    lbu $at, CPU_STATE_GBC(CPUState)
    or $at, $at, $v0
    bnez $at, _GB_WRITE_REG_LCDC_STATUS_KEEP
    ori Param0, Param0, REG_LCDC_H_BLANK_INT | REG_LCDC_V_BLANK_INT | REG_LCDC_LYC_INT

    # the write counts at its end, and by then the phase may have changed: phase 0 or a new line may have begun
    lw $v1, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add $v1, $v1, CPUState
_GB_WRITE_REG_LCDC_STATUS_NEXT:
    addi $at, CPUState, CPU_STATE_STOPPING_POINT_SIZE * CPU_STATE_STOPPING_POINT_MAX_COUNT
    beq $v1, $at, _GB_WRITE_REG_LCDC_STATUS_QUIRK
    lw TMP2, CPU_STATE_STOPPING_POINTS($v1)
    srl $at, TMP2, 8
    sltu $at, $at, CYCLES_RUN
    beqz $at, _GB_WRITE_REG_LCDC_STATUS_QUIRK
    andi TMP2, TMP2, 0xFF
    addi $v1, $v1, CPU_STATE_STOPPING_POINT_SIZE
    xori $at, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_0
    bnez $at, _GB_WRITE_REG_LCDC_STATUS_LINE
    xori $at, TMP2, CPU_STOPPING_POINT_TYPE_SCREEN_2
    j _GB_WRITE_REG_LCDC_STATUS_QUIRK
    andi Param0, Param0, 0xFF ^ REG_LCDC_STATUS_MODE
_GB_WRITE_REG_LCDC_STATUS_LINE:
    bnez $at, _GB_WRITE_REG_LCDC_STATUS_NEXT
    andi $at, Param0, REG_LCDC_OAM_INT # then the line has asked already
    bnez $at, _GB_WRITE_REG_LCDC_STATUS_QUIRK
    nop
    andi Param0, Param0, 0xFF ^ REG_LCDC_STATUS_MODE
    ori Param0, Param0, REG_LCDC_STATUS_MODE_2
    addi TMP3, TMP3, 1
_GB_WRITE_REG_LCDC_STATUS_QUIRK:
    andi $at, Param0, REG_LCDC_OAM_INT # was off as the line is low, or doesn't count now
    jal CHECK_LCDC_STAT_FLAG
    xor Param0, Param0, $at
    beqz $v0, _GB_WRITE_REG_LCDC_STATUS_KEEP
    nop
    sw VAL, 4($sp)
    jal REQUEST_INTERRUPT
    li VAL, INTERRUPT_LCD_STAT
    lw VAL, 4($sp)
    li $v0, 1
_GB_WRITE_REG_LCDC_STATUS_KEEP:
    read_register_direct Param0, REG_LCDC_STATUS
    read_register_direct TMP3, REG_LY

    # prevent writing readonly registers
    andi VAL, VAL, %lo(~(REG_LCDC_STATUS_MODE | REG_LCDC_STATUS_LYC))
    andi $at, Param0, (REG_LCDC_STATUS_MODE | REG_LCDC_STATUS_LYC)
    or VAL, VAL, $at

    write_register_direct VAL, REG_LCDC_STATUS

    # local: turned on during phase 0, the interrupt of phase 2 still comes a cycle before the line
    andi $at, VAL, REG_LCDC_OAM_INT | REG_LCDC_H_BLANK_INT | REG_LCDC_STATUS_MODE
    xori $at, $at, REG_LCDC_OAM_INT
    bnez $at, _GB_WRITE_REG_LCDC_STATUS_CHECK
    nop
    jal REMOVE_STOPPING_POINT
    li Param0, CPU_STOPPING_POINT_TYPE_STAT_EARLY
    lw $v1, CPU_STATE_NEXT_STOPPING_POINT(CPUState)
    add $v1, $v1, CPUState
_GB_WRITE_REG_LCDC_STATUS_SEARCH:
    addi $at, CPUState, CPU_STATE_STOPPING_POINT_SIZE * CPU_STATE_STOPPING_POINT_MAX_COUNT
    beq $v1, $at, _GB_WRITE_REG_LCDC_STATUS_CHECK
    lw TMP2, CPU_STATE_STOPPING_POINTS($v1)
    andi $at, TMP2, 0xFF
    addi $at, $at, -CPU_STOPPING_POINT_TYPE_SCREEN_1
    sltiu $at, $at, 2 # SCREEN_1 or SCREEN_2
    beqz $at, _GB_WRITE_REG_LCDC_STATUS_SEARCH
    addi $v1, $v1, CPU_STATE_STOPPING_POINT_SIZE
    srl TMP2, TMP2, 8
    addi TMP2, TMP2, -1
    sltu $at, TMP2, CYCLES_RUN
    bnez $at, _GB_WRITE_REG_LCDC_STATUS_CHECK
    sll TMP2, TMP2, 8
    jal QUEUE_STOPPING_POINT
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_STAT_EARLY
_GB_WRITE_REG_LCDC_STATUS_CHECK:
    read_register_direct TMP3, REG_LY
    j _GB_CHECK_RISING_STAT
    move Param0, VAL

_GB_WRITE_REG_LCDC_STATUS_OFF: # local: no interrupt while the LCD is off
    andi VAL, VAL, %lo(~(REG_LCDC_STATUS_MODE | REG_LCDC_STATUS_LYC))
    andi $at, Param0, (REG_LCDC_STATUS_MODE | REG_LCDC_STATUS_LYC)
    or VAL, VAL, $at
    jr $ra
    write_register_direct VAL, REG_LCDC_STATUS

############################

_GB_WRITE_REG_LCY:
    read_register_direct $at, REG_LCDC # local
    andi $at, $at, REG_LCDC_LCD_ENABLE
    beqz $at, _GB_WRITE_REGISTER
    nop
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    
    read_register_direct Param0, REG_LCDC_STATUS
    jal CHECK_LCDC_STAT_FLAG
    read_register_direct TMP3, REG_LY

    # write LYC
    write_register_direct VAL, REG_LYC

    # todo LYC flags
    andi Param0, Param0, %lo(~REG_LCDC_STATUS_LYC)
    bne TMP3, VAL, _GB_WRITE_REG_LCY_SKIP_COMP_SET
    nop
    # write LCDC status back
    ori Param0, Param0, REG_LCDC_STATUS_LYC
_GB_WRITE_REG_LCY_SKIP_COMP_SET:
    write_register_direct Param0, REG_LCDC_STATUS

_GB_CHECK_RISING_STAT:
    jal CHECK_LCDC_STAT_FLAG
    move $v1, $v0

    # look for rising STAT_FLAG
    slt $v1, $v1, $v0
    beqz $v1, _GB_CHECK_RISING_STAT_FINISH
    nop

    jal REQUEST_INTERRUPT
    li VAL, INTERRUPT_LCD_STAT

_GB_CHECK_RISING_STAT_FINISH:
    lw $ra, 0($sp)
    jr $ra
    addi $sp, $sp, 8 
    
############################

_GB_WRITE_DMA:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    # cancel any existing DMA
    jal REMOVE_STOPPING_POINT
    li Param0, CPU_STOPPING_POINT_TYPE_DMA

    write_register_direct VAL, REG_DMA # save DMA addresss
    write_register_direct $zero, _REG_DMA_CURRENT # restart dma copy
    addi $at, CYCLES_RUN, CYCLES_PER_INSTR
    write_register16_direct $at, _REG_DMA_LAST_CYCLE # start copy 1 cycle from now

    addi TMP2, CYCLES_RUN, CYCLES_PER_INSTR * 2
    sll TMP2, TMP2, 8
    addi TMP2, TMP2, CPU_STOPPING_POINT_TYPE_DMA # first byte finsihes 2 cycles from now
    lw $ra, 0($sp)
    j QUEUE_STOPPING_POINT
    addi $sp, $sp, 8 

############################

_GB_SPEED_KEY1:
    read_register_direct $at, REG_KEY1
    andi $at, $at, %lo(~REG_KEY1_PREPARE_SWITCH)
    andi VAL, VAL, REG_KEY1_PREPARE_SWITCH
    or VAL, VAL, $at
    jr $ra
    write_register_direct VAL, REG_KEY1
    
############################

    .data
    .align 2
.global gBGPColors
gBGPColors:
    .half 0b1110011111110101, 0b1000111000011101, 0b0011001101010101, 0b0000100011001001
.global gOBP0Colors
gOBP0Colors:
    .half 0b1110011111110101, 0b1000111000011101, 0b0011001101010101, 0b0000100011001001
.global gOBP1Colors
gOBP1Colors:
    .half 0b1110011111110101, 0b1000111000011101, 0b0011001101010101, 0b0000100011001001

    .align 4
.global gPalleteDirty
gPalleteDirty:
    .word 1
.global gCyclesWaitingForMode0
gCyclesWaitingForMode0:
    .word 0
    .text

_GB_WRITE_BGP:
    write_register_direct VAL, REG_BGP
    la $at, MEMORY_BG_PAL
    la TMP2, gBGPColors
    j _GB_WRITE_DMA_PAL
    add ADDR, Memory, $at

_GB_WRITE_OBP0:
    write_register_direct VAL, REG_OBP0
    la $at, MEMORY_OBJ_PAL
    la TMP2, gOBP0Colors
    j _GB_WRITE_DMA_PAL
    add ADDR, Memory, $at

_GB_WRITE_OBP1:
    write_register_direct VAL, REG_OBP1
    la $at, MEMORY_OBJ_PAL + 8 # second palette index
    la TMP2, gOBP1Colors
    j _GB_WRITE_DMA_PAL
    add ADDR, Memory, $at

_GB_WRITE_DMA_PAL:
    lbu $at, CPU_STATE_GBC(CPUState)
    bnez $at, _GB_WRITE_DMA_PAL_SKIP

    andi $at, VAL, 0x03
    sll $at, $at, 1
    add $at, TMP2, $at
    lhu $at, 0($at)
    sh $at, 0(ADDR)

    andi $at, VAL, 0x0C
    srl $at, $at, 1
    add $at, TMP2, $at
    lhu $at, 0($at)
    sh $at, 2(ADDR)

    andi $at, VAL, 0x30
    srl $at, $at, 3
    add $at, TMP2, $at
    lhu $at, 0($at)
    sh $at, 4(ADDR)

    andi $at, VAL, 0xC0
    srl $at, $at, 5
    add $at, TMP2, $at
    lhu $at, 0($at)
    sh $at, 6(ADDR)

    la $at, gPalleteDirty
    li TMP2, 1
    jr $ra
    sw TMP2, 0($at)

_GB_WRITE_DMA_PAL_SKIP:
    jr $ra
    nop

_GB_WRITE_VBK:
    andi VAL, VAL, 0x1
    write_register_direct VAL, REG_VBK
    
    save_state_on_stack

.if DEBUG
    addi $sp, $sp, -8
.endif

    move $a0, Memory
    move $a1, VAL
    call_c_fn setVRAMBank, 2
    move $a2, VAL

.if DEBUG
    addi $sp, $sp, 8
.endif

    restore_state_from_stack
    jr $ra
    nop

######################

_GB_WRITE_REG_UNLOAD_BIOS:
    addi $sp, $sp, -_WRITE_CALLBACK_FRAME_SIZE
    sh GB_PC, 0x8($sp)
    sh GB_SP, 0xA($sp)

    sw CYCLES_RUN, 0xC($sp)
    sw CPUState, 0x10($sp)
    sw Memory, 0x14($sp)
    sw CycleTo, 0x18($sp)
    sw $ra, 0x20($sp)
    sw $fp, 0x24($sp)

    read_register_direct $at, REG_UNLOAD_BIOS
    bnez $at, _GB_WRITE_REG_UNLOAD_BIOS_SKIP
    li $at, 1
    write_register_direct $at, REG_UNLOAD_BIOS

    move $a0, Memory
    call_c_fn unloadBIOS, 1

    lhu GB_SP, 0xA($sp)

    lw CYCLES_RUN, 0xC($sp)
    lw CPUState, 0x10($sp)
    lw Memory, 0x14($sp)
    lw CycleTo, 0x18($sp)
    
    jal SET_GB_PC
    lhu Param0, 0x8($sp)

    lw $ra, 0x20($sp)
    lw $fp, 0x24($sp)


    lbu $at, CPU_STATE_GBC(CPUState)
    bnez $at, _GB_WRITE_REG_UNLOAD_BIOS_CGB

    li GB_A, 0x01
    li GB_F, 0xB0
    li GB_B, 0x00
    li GB_C, 0x13
    li GB_D, 0x00
    li GB_E, 0xD8
    li GB_H, 0x01
    li GB_L, 0x4D
    li GB_SP, 0xFFFE

    jr $ra
    addi $sp, $sp, _WRITE_CALLBACK_FRAME_SIZE

_GB_WRITE_REG_UNLOAD_BIOS_CGB:
    li GB_A, 0x11
    li GB_F, 0x80
    li GB_B, 0x00
    li GB_C, 0x00
    li GB_D, 0xFF
    li GB_E, 0x56
    li GB_H, 0x00
    li GB_L, 0x0D
    li GB_SP, 0xFFFE

_GB_WRITE_REG_UNLOAD_BIOS_SKIP:
    jr $ra
    addi $sp, $sp, _WRITE_CALLBACK_FRAME_SIZE


_GB_WRITE_MASKED_HDMA1:
    j _GB_BASIC_REGISTER_WRITE
    andi VAL, VAL, 0xFF

_GB_WRITE_MASKED_HDMA2:
    j _GB_BASIC_REGISTER_WRITE
    andi VAL, VAL, 0xF0

_GB_WRITE_MASKED_HDMA3:
    j _GB_BASIC_REGISTER_WRITE
    andi VAL, VAL, 0x1F

_GB_WRITE_MASKED_HDMA4:
    j _GB_BASIC_REGISTER_WRITE
    andi VAL, VAL, 0xF0

_GB_START_DMA:
    lbu $at, CPU_STATE_GBC(CPUState)
    beqz $at, _GB_SKIP_DMA
    andi $at, VAL, 0x7F
    read_register_direct TMP2, REG_HDMA5
    write_register_direct $at, REG_HDMA5
    andi $at, VAL, 0x80
    bnez $at, _GB_SKIP_DMA
    nop
    or $at, VAL, TMP2
    andi $at, $at, 0x80
    beqz $at, _GB_STOP_DMA

    addi CYCLES_RUN, CYCLES_RUN, 1
    addi $sp, $sp, -8
    sw $ra, 0($sp)
_GB_DMA_LOOP:
    jal GB_DMA_BLOCK
    nop
    beqz $v0, _GB_DMA_LOOP
    nop
    lw $ra, 0($sp)
    addi $sp, $sp, 8
_GB_SKIP_DMA:
    jr $ra
    nop

_GB_STOP_DMA:
    li $at, 0xFF
    jr $ra
    write_register_direct $at, REG_HDMA5

GB_DMA_BLOCK:
.if PICTURE # local
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal BLOCK_COPY_GUARD
    nop
    lw $ra, 0($sp)
    addi $sp, $sp, 8
.endif
    read_register_direct $at, REG_KEY1
    andi $at, $at, REG_KEY1_CURRENT_SPEED
    beqz $at, _GB_DMA_BLOCK_START
    addi CYCLES_RUN, CYCLES_RUN, 8
    addi CYCLES_RUN, CYCLES_RUN, 8
_GB_DMA_BLOCK_START:
    read_register_direct $at, REG_HDMA1
    sll TMP2, $at, 8
    read_register_direct $at, REG_HDMA2
    or TMP2, TMP2, $at

    addi TMP2, TMP2, 0x10
    andi $at, TMP2, 0xFF
    write_register_direct $at, REG_HDMA2
    srl $at, TMP2, 8
    write_register_direct $at, REG_HDMA1
    addi TMP2, TMP2, -0x10
    
    read_register_direct $at, REG_HDMA3
    sll TMP3, $at, 8
    read_register_direct $at, REG_HDMA4
    or TMP3, TMP3, $at

    addi TMP3, TMP3, 0x10
    andi $at, TMP3, 0xFF
    write_register_direct $at, REG_HDMA4
    srl $at, TMP3, 8
    write_register_direct $at, REG_HDMA3
    addi TMP3, TMP3, -0x10

    andi $at, TMP2, 0xF000
    srl $at, 10
    add $at, $at, Memory
    lw $at, MEMORY_ADDR_TABLE($at)
    andi TMP2, TMP2, 0xFF0
    add TMP2, TMP2, $at

.if PICTURE # local
    lui $at, %hi(gVramMarks)
    lw $at, %lo(gVramMarks)($at)
    andi VAL, TMP3, 0x1FF0
    srl VAL, VAL, 9
    addu VAL, VAL, $at
    li $v0, 1
    sb $v0, 0x200(VAL)
    andi VAL, TMP3, 0x1FF0
    srl VAL, VAL, 4
    addu $at, $at, VAL
    sb $v0, 0($at)
.endif
    addi TMP3, TMP3, 0x8000
    andi $at, TMP3, 0xF000
    srl $at, 10
    add $at, $at, Memory
    lw $at, MEMORY_ADDR_TABLE($at)
    andi TMP3, TMP3, 0xFF0
    add TMP3, TMP3, $at

    lw $at, 0(TMP2)
    sw $at, 0(TMP3)
    lw $at, 4(TMP2)
    sw $at, 4(TMP3)
    lw $at, 8(TMP2)
    sw $at, 8(TMP3)
    lw $at, 12(TMP2)
    sw $at, 12(TMP3)

    read_register_direct TMP2, REG_HDMA5
    andi $at, TMP2, 0x7F
    beqz $at, _GB_DMA_BLOCK_DONE

    addi TMP2, TMP2, -1
    write_register_direct TMP2, REG_HDMA5

    jr $ra
    li $v0, 0
_GB_DMA_BLOCK_DONE:
    li $at, 0xFF # value when DMA is done
    write_register_direct $at, REG_HDMA5
    jr $ra
    li $v0, 1

############################ 


_GB_WRITE_PALETTE_0:
    j _GB_WRITE_PALETTE
    li Param0, 0

_GB_WRITE_PALETTE_1:
    j _GB_WRITE_PALETTE
    li Param0, 1

_GB_WRITE_PALLETE_ADDR_0:
    j _GB_WRITE_PALLETE_ADDR
    li Param0, 0

_GB_WRITE_PALLETE_ADDR_1:
    j _GB_WRITE_PALLETE_ADDR
    li Param0, 1


_GB_WRITE_PALETTE:
    # local: while a line is drawn the colors can't be written, only the place moves on
    read_register_direct $at, REG_LCDC_STATUS
    andi $at, $at, REG_LCDC_STATUS_MODE
    addi $at, $at, -3
    bnez $at, _GB_WRITE_PALETTE_OPEN
    sll TMP3, Param0, 1
    add TMP3, TMP3, Memory
    lbu $at, (MEMORY_MISC_START+REG_BCPS-MM_REGISTER_START)(TMP3)
    andi $at, $at, 0x80
    bnez $at, _GB_WRITE_PALETTE_NEXT
    nop
    jr $ra
    nop
_GB_WRITE_PALETTE_OPEN:
.if PICTURE # local: the lines before this one keep the old colors
    lui $at, %hi(gPalleteDirty)
    lw $at, %lo(gPalleteDirty)($at)
    bnez $at, _GB_WRITE_PALETTE_KNOWN
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    la $at, picture_colors
    jal CALL_C
    nop
    lw $ra, 0($sp)
_GB_WRITE_PALETTE_KNOWN:
    addi $sp, $sp, 8
.endif
    la $at, gPalleteDirty
    li TMP2, 1
    sw TMP2, 0($at)

    sll TMP3, Param0, 1
    add TMP3, TMP3, Memory # TMP3 used to point to memory register

    li $at, MEMORY_BG_PAL
    sll TMP2, Param0, 6
    add TMP2, TMP2, $at # TMP2 used to point to palette
    add TMP2, TMP2, Memory

    lbu $at, (MEMORY_MISC_START+REG_BCPS-MM_REGISTER_START)(TMP3)
    andi $at, $at, 0x3F
    add TMP2, TMP2, $at
    sb VAL, 0(TMP2)
    
    lbu $at, (MEMORY_MISC_START+REG_BCPS-MM_REGISTER_START)(TMP3)
    andi $at, $at, 0x80
    beqz $at, _GB_BASIC_REGISTER_WRITE
    nop
_GB_WRITE_PALETTE_NEXT:
    lbu VAL, (MEMORY_MISC_START+REG_BCPS-MM_REGISTER_START)(TMP3)
    addi ADDR, ADDR, -1
    addi VAL, VAL, 1
    andi VAL, VAL, 0xBF

    # intentionally fall through
_GB_WRITE_PALLETE_ADDR:
    sll TMP3, Param0, 1
    add TMP3, TMP3, Memory # TMP3 used to point to memory register
    
    sb VAL, (MEMORY_MISC_START+REG_BCPS-MM_REGISTER_START)(TMP3)
    
    li $at, MEMORY_BG_PAL
    sll TMP2, Param0, 6
    add TMP2, TMP2, $at # TMP2 used to point to palette
    add TMP2, TMP2, Memory
    andi $at, VAL, 0x3F
    add TMP2, TMP2, $at

    lbu $at, 0(TMP2)

    jr $ra
    sb $at, (MEMORY_MISC_START+REG_BCPD-MM_REGISTER_START)(TMP3)

############################

_GB_WRITE_SVBK:
    andi VAL, VAL, 0x7
    write_register_direct VAL, REG_SVBK

    save_state_on_stack
.if DEBUG
    addi $sp, $sp, -8
.endif

    move $a0, Memory
    move $a1, VAL
    call_c_fn setInternalRamBank, 2

.if DEBUG
    addi $sp, $sp, 8
.endif

    restore_state_from_stack
    jr $ra
    nop
