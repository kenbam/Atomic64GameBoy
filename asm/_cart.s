# local file, ours: cartridge memory that is not plain, see src/cart.c

########################
# The clock of an MBC3
########################
.global CLOCK_READ
CLOCK_READ:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal GB_CALC_UNSCALED_CLOCKS
    nop
    la $at, clock_read
    jal CALL_C
    nop
    lw $ra, 0($sp)
    lui $v0, %hi(gClockByte)
    lw $v0, %lo(gClockByte)($v0)
    jr $ra
    addi $sp, $sp, 8
.global CLOCK_WRITE
CLOCK_WRITE:
    addi $sp, $sp, -8
    sw $ra, 0($sp)
    jal GB_CALC_UNSCALED_CLOCKS
    nop
    la $at, clock_write
    j _CALL_SOUND
    nop

########################
# 2 KB of memory show up four times
########################
.global CART_READ_2K
CART_READ_2K:
    lw $at, (MEMORY_ADDR_TABLE + 4 * 0xA)(Memory)
    andi $v0, ADDR, 0x7FF
    addu $at, $at, $v0
    jr $ra
    lbu $v0, 0($at)
.global CART_WRITE_2K
CART_WRITE_2K:
    lw $at, (MEMORY_ADDR_TABLE + 4 * 0xA)(Memory)
    andi $v0, ADDR, 0x7FF
    addu $at, $at, $v0
    jr $ra
    sb VAL, 0($at)
