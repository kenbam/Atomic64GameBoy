# Draws up to 16 lines of the Game Boy or Game Boy Color, 160 bytes each.
# Every byte is a color number: background palette * 4 + color, sprites from 32, white 64.
#include <rsp_queue.inc>

    # A line's record, written by the CPU core at the start of the line: FF40 to FF4B, then the window's line or FF
    #define LCDC    0
    #define SCY     2
    #define SCX     3
    #define WX      11
    #define WINLINE 12

    # One layer: what is loaded, its map row, attributes, 21 tiles
    #define KEY     0
    #define ATTR    8
    #define MAP     32
    #define MAP2    64
    #define TILES   96
    #define LAYER   432

    .set noreorder
    .data
    RSPQ_BeginOverlayHeader
        RSPQ_DefineCommand Cmd_Jobs, 16
    RSPQ_EndOverlayHeader
    RSPQ_EmptySavedState

    .align 4
# Move pixel p's low bit to bit 7 (high part of the product) and its high bit to bit 8. Second pair: mirrored
BITS:
    .half 0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000, 0x4000, 0x8000
    .half 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080, 0x0100
    .half 0x8000, 0x4000, 0x2000, 0x1000, 0x0800, 0x0400, 0x0200, 0x0100
    .half 0x0100, 0x0080, 0x0040, 0x0020, 0x0010, 0x0008, 0x0004, 0x0002
MASKS:
    .half 0x0080, 0x0100, 0x0180, 0x3F80, 0x4000, 0, 0, 0

    .bss
    .align 4
RECORDS:    .ds.b 256
JOB:        .ds.b 32
STATE:      .ds.b 16        # Jobs left, address of the next one, video RAM, done word
OAM:        .ds.b 160
GROUND:     .ds.b LAYER
WINDOW:     .ds.b LAYER
PIXELS:     .ds.b 176
LINE:       .ds.b 192
OBJECTS:    .ds.b 368       # 16-bit, 8 pixels of room on the left
SPRITES:    .ds.b 80        # 8 bytes of tile data each
FOUND:      .ds.b 24
DONE:       .ds.b 8

    .text
    #define line    s1
    #define count   s2
    #define record  s3
    #define out     s5
    #define vram    s6
    #define color   s7
    #define vmasks  $v29
    #define M_LOW   vmasks.e0
    #define M_HIGH  vmasks.e1
    #define M_COLOR vmasks.e2
    #define M_NUMBER vmasks.e3
    #define M_PRIO  vmasks.e4

    # A job, 32 bytes: first line << 16 | number of lines << 8 | color, number of runs, runs, records, picture, OAM.
    # a0: number of jobs, a1: jobs, a2: the RSP's copy of video RAM, a3: done word
    .func Cmd_Jobs
Cmd_Jobs:
    andi a0, 0xFFFF
    sw a0, %lo(STATE) + 0
    sw a1, %lo(STATE) + 4
    sw a2, %lo(STATE) + 8
    sw a3, %lo(STATE) + 12
NextJob:
    lw s0, %lo(STATE) + 4
    addi t4, s0, 32
    sw t4, %lo(STATE) + 4
    li s4, %lo(JOB)
    jal DMAIn
    li t0, DMA_SIZE(32, 1)
    lw count, %lo(JOB) + 4
    lw vram, %lo(STATE) + 8
    bnez count, Blocks
    lw a1, %lo(JOB) + 8
Lines:
    lw a0, %lo(JOB) + 0
    lw a2, %lo(JOB) + 12
    lw out, %lo(JOB) + 16
    srl line, a0, 16
    andi line, 0xFF
    srl count, a0, 8
    andi count, 0xFF
    andi color, a0, 1
    vne $v01, vzero, vzero  # Clears the carry that every vne looks at
    li t3, %lo(MASKS)
    lqv vmasks, 0,t3
    move s0, a2
    li s4, %lo(RECORDS)
    sll t0, count, 4
    jal DMAInAsync
    addi t0, -1
    lw s0, %lo(JOB) + 20
    li s4, %lo(OAM)
    jal DMAIn
    li t0, DMA_SIZE(160, 1)
    li t3, -1
    sw t3, %lo(GROUND + KEY)
    sw t3, %lo(WINDOW + KEY)
    li record, %lo(RECORDS)

NextLine:
    lbu t3, LCDC(record)
    andi t4, t3, 1
    or t4, color
    beqz t4, NoGround
    lbu t4, SCY(record)
    lbu a2, SCX(record)
    add t4, line
    andi v1, t4, 7
    srl a0, t4, 3
    andi a0, 31
    andi a1, t3, 0x08
    sll a1, 7
    srl a2, 3
    jal Fetch
    li a3, %lo(GROUND)
    jal Decode
    li v0, %lo(PIXELS)
    lbu t4, SCX(record)
    andi t4, 7
    addi t4, %lo(PIXELS)
    li t5, %lo(LINE)
    jal CopyPixels
    li t6, 160
    b Window
    lbu t4, WINLINE(record)
NoGround:
    jal DMAWaitIdle
    li t4, 0x4040
    mtc2 t4, $v01.e0
    vor $v02, vzero, $v01.e0
    li t5, %lo(LINE)
    li t6, 160
1:  sqv $v02, 0,t5
    addi t6, -16
    bgtz t6, 1b
    addi t5, 16
    lbu t4, WINLINE(record)

Window:
    xori t5, t4, 0xFF
    beqz t5, Sprites
    andi v1, t4, 7
    srl a0, t4, 3
    andi a1, t3, 0x40
    sll a1, 4
    li a2, 0
    jal Fetch
    li a3, %lo(WINDOW)
    jal Decode
    li v0, %lo(PIXELS)
    lbu t6, WX(record)
    addi t6, -7
    bgez t6, 1f
    li t4, %lo(PIXELS)
    sub t4, t6             # Starts left of the picture
    li t6, 0
1:  addi t5, t6, %lo(LINE)
    li t7, 160
    jal CopyPixels
    sub t6, t7, t6

Sprites:
    lbu t3, LCDC(record)
    andi t4, t3, 2
    beqz t4, NoSprites
    andi a1, t3, 4
    sll a1, 1
    addi a1, 8              # Height
    # The first ten sprites of the line. FOUND holds x << 8 | place in OAM, only the place for Color
    li a0, %lo(OAM)
    li t9, 0                # Bytes in FOUND
    addi a2, line, 16
1:  lbu t4, 0(a0)
    sub t4, a2, t4
    sltu t5, t4, a1
    bnez t5, Found
    addi a0, 4
FoundNext:
    sltiu t5, a0, %lo(OAM) + 160
    bnez t5, 1b
    nop
Searched:
    beqz t9, NoSprites
    li t8, 0
    # Load the row of each
LoadSprite:
    lhu t4, %lo(FOUND)(t8)
    andi t4, 0xFF
    lbu t5, %lo(OAM)+0(t4)
    lbu t6, %lo(OAM)+2(t4)
    lbu t7, %lo(OAM)+3(t4)
    sub t5, a2, t5          # Row
    andi t0, t7, 0x40
    beqz t0, 1f
    addi t0, a1, -1
    xor t5, t0
1:  andi t0, a1, 16
    srl t0, 4
    nor t0, zero, t0
    and t6, t0              # Tall ones begin at an even tile
    sll t6, 4
    sll t5, 1
    add t6, t5
    beqz color, 1f
    andi t0, t7, 8
    sll t0, 10
    add t6, t0
1:  sll s4, t8, 2
    addi s4, %lo(SPRITES)
    add s0, vram, t6
    jal DMAInAsync
    li t0, DMA_SIZE(8, 1)
    addi t8, 2
    bne t8, t9, LoadSprite
    nop
    li t4, %lo(OBJECTS)
1:  sqv vzero, 0x00,t4
    sqv vzero, 0x10,t4
    addi t4, 32
    sltiu t5, t4, %lo(OBJECTS) + 352
    bnez t5, 1b
    nop
    jal DMAWaitIdle
    nop
    # Draw them, the most important last
DrawSprite:
    addi t9, -2
    lhu t4, %lo(FOUND)(t9)
    andi t4, 0xFF
    lbu t5, %lo(OAM)+0(t4)
    lbu t6, %lo(OAM)+1(t4)  # x
    lbu t7, %lo(OAM)+3(t4)
    sltiu t0, t6, 168
    beqz t0, DrawNext
    sub t5, a2, t5
    andi t0, t7, 0x40
    beqz t0, 1f
    addi t0, a1, -1
    xor t5, t0
1:  andi t5, 3              # The load kept the lower three bits of the address
    sll t5, 1
    sll t0, t9, 2
    add t5, t0
    addi t5, %lo(SPRITES)
    lsv $v01.e0, 0,t5
    andi t0, t7, 0x20
    addi t0, %lo(BITS)
    lqv $v02, 0x00,t0
    lqv $v03, 0x10,t0
    beqz color, 1f
    srl t0, t7, 4
    move t0, t7
    b 2f
    andi t0, 7
1:  andi t0, 1
2:  sll t0, 2
    addi t0, 32
    andi t7, 0x80
    or t0, t7
    sll t0, 7
    mtc2 t0, $v04.e0
    sll t6, 1
    addi t6, %lo(OBJECTS)
    ldv $v05.e0, 0,t6
    ldv $v05.e4, 8,t6
    vmudl $v02, $v02, $v01.e0
    vmudn $v03, $v03, $v01.e0
    vand $v02, $v02, M_LOW
    vand $v03, $v03, M_HIGH
    vor $v02, $v02, $v03
    vor $v03, $v02, $v04.e0
    vne $v06, $v02, vzero
    vmrg $v05, $v03, $v05
    sdv $v05.e0, 0,t6
    sdv $v05.e4, 8,t6
DrawNext:
    bnez t9, DrawSprite
    nop
    b Merge
    li t6, %lo(OBJECTS) + 16

NoSprites:
    beqz color, LineReady
    li t6, %lo(OBJECTS) + 16
    # Color still has to take the priority bit out of the background
    li t4, %lo(OBJECTS)
1:  sqv vzero, 0x00,t4
    sqv vzero, 0x10,t4
    addi t4, 32
    sltiu t5, t4, %lo(OBJECTS) + 352
    bnez t5, 1b
    nop

Merge:
    # On the Color, LCDC bit 0 off puts all sprites in front
    vor $v07, vzero, M_PRIO
    andi t4, t3, 1
    bnez t4, 1f
    li t5, %lo(LINE)
    vxor $v07, $v07, $v07
1:  li t7, 160
2:  luv $v01, 0,t5
    lqv $v02, 0,t6
    vor $v04, $v01, $v02
    vand $v03, $v01, M_COLOR
    vand $v04, $v04, $v07
    addi t6, 16
    vne $v05, $v03, vzero
    addi t7, -8
    vmrg $v04, $v04, vzero  # The bit counts only where the background has a color
    vne $v05, $v02, vzero
    vmrg $v06, $v02, $v01
    vne $v05, $v04, vzero
    vmrg $v06, $v01, $v06
    vand $v06, $v06, M_NUMBER
    suv $v06, 0,t5
    bnez t7, 2b
    addi t5, 8

LineReady:
    move s0, out
    li s4, %lo(LINE)
    jal DMAOutAsync
    li t0, DMA_SIZE(160, 1)
    addi out, 160
    addi line, 1
    addi record, 16
    addi count, -1
    bnez count, NextLine
    nop
    lw t4, %lo(STATE) + 0
    addi t4, -1
    bnez t4, NextJob
    sw t4, %lo(STATE) + 0
    jal DMAWaitIdle
    nop
    # The CPU looks at this word
    lw s0, %lo(STATE) + 12
    li s4, %lo(DONE)
    sw line, 0(s4)
    jal DMAOut
    li t0, DMA_SIZE(8, 1)
    j RSPQ_Loop
    nop

Found:
    li t4, %lo(OAM) + 4
    sub t4, a0, t4
    bnez color, FoundPut
    move t6, t9
    lbu t5, -3(a0)          # x first, then the place
    sll t5, 8
    or t4, t5
1:  beqz t6, FoundPut
    nop
    lhu t5, %lo(FOUND)-2(t6)
    sltu t0, t4, t5
    beqz t0, FoundPut
    nop
    sh t5, %lo(FOUND)(t6)
    b 1b
    addi t6, -2
FoundPut:
    sh t4, %lo(FOUND)(t6)
    addi t9, 2
    xori t5, t9, 20
    bnez t5, FoundNext
    nop
    b Searched
    nop
    .endfunc

    # Brings the RSP's copy of video RAM up to date. count: number of runs, a1: runs
    # A run is 8 bytes: address of the new bytes, place in the copy << 16 | bytes, at most 432
    .func Blocks
Blocks:
    move s0, a1
    li s4, %lo(RECORDS)
    jal DMAIn
    li t0, DMA_SIZE(256, 1)
    addi a1, 256
    li record, %lo(RECORDS)
1:  lw s0, 0(record)
    lhu t9, 6(record)
    addi t9, -1
    li s4, %lo(GROUND)
    jal DMAInAsync
    move t0, t9
    lhu s0, 4(record)
    add s0, vram
    li s4, %lo(GROUND)
    jal DMAOutAsync
    move t0, t9
    addi count, -1
    beqz count, BlocksDone
    addi record, 8
    xori t4, record, %lo(RECORDS) + 256
    bnez t4, 1b
    nop
    b Blocks
    nop
BlocksDone:
    jal DMAWaitIdle
    nop
    j Lines
    nop
    .endfunc

    # Loads a layer's row of 21 tiles, unless it is there already.
    # a0: row of the map, a1: 0x400 for the second map, a2: first column, a3: layer, t3: LCDC
    .func Fetch
Fetch:
    sll t4, a2, 8
    or t4, a0
    or t4, a1
    andi t5, t3, 0x10
    sll t5, 12
    or t4, t5
    lw t5, KEY(a3)
    beq t4, t5, JrRa
    sw t4, KEY(a3)
    move t8, ra
    sll s0, a0, 5
    add s0, a1
    addi s0, 0x1800
    add s0, vram
    addi s4, a3, MAP
    jal DMAInAsync
    li t0, DMA_SIZE(32, 1)
    addi s0, 0x2000
    addi s4, a3, MAP2
    jal DMAIn
    li t0, DMA_SIZE(32, 1)
    li t9, 0
1:  add t4, a2, t9
    andi t4, 31
    add t4, a3
    lbu t5, MAP(t4)
    beqz color, 2f
    li t6, 0
    lbu t6, MAP2(t4)
2:  add t7, a3, t9
    sb t6, ATTR(t7)
    andi t4, t3, 0x10
    bnez t4, 3f
    andi t6, 8
    xori t5, 0x80           # Numbers from -128, relative to tile 256
    addi t5, 0x80
3:  sll t5, 4
    sll t6, 10
    add t5, t6
    add s0, vram, t5
    sll t4, t9, 4
    add s4, a3, t4
    addi s4, TILES
    jal DMAInAsync
    li t0, DMA_SIZE(16, 1)
    addi t9, 1
    xori t4, t9, 21
    bnez t4, 1b
    nop
    jal DMAWaitIdle
    nop
    jr t8
    nop
    .endfunc

    # Makes 168 pixels at v0 from row v1 of layer a3
    .func Decode
Decode:
    addi t9, a3, 21
    move t8, a3
    addi t7, a3, TILES
1:  lbu t4, ATTR(t8)
    andi t5, t4, 0x40
    beqz t5, 2f
    move t6, v1
    xori t6, 7
2:  sll t6, 1
    add t6, t7
    lsv $v01.e0, 0,t6
    andi t5, t4, 0x20
    addi t5, %lo(BITS)
    lqv $v02, 0x00,t5
    lqv $v03, 0x10,t5
    andi t5, t4, 7
    sll t5, 2
    andi t4, 0x80
    or t5, t4
    sll t5, 7
    mtc2 t5, $v04.e0
    vmudl $v02, $v02, $v01.e0
    vmudn $v03, $v03, $v01.e0
    addi t8, 1
    addi t7, 16
    vand $v02, $v02, M_LOW
    vand $v03, $v03, M_HIGH
    vor $v02, $v02, $v04.e0
    vor $v02, $v02, $v03
    suv $v02, 0,v0
    bne t8, t9, 1b
    addi v0, 8
    jr ra
    nop
    .endfunc

    # t6 pixels from t4 to t5, both at any address. Writes up to 7 more.
    .func CopyPixels
CopyPixels:
    move t8, ra
    jal DMAWaitIdle         # The line before may still be on its way out
    nop
1:  ldv $v01.e0, 0,t4
    addi t4, 8
    addi t6, -8
    sdv $v01.e0, 0,t5
    bgtz t6, 1b
    addi t5, 8
    jr t8
    nop
    .endfunc
