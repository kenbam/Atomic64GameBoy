# The last step of the sound on the RSP, to compare its cost with sound_mix. Same numbers, to the bit.
#include <rsp_queue.inc>
    .set noreorder
    .data
    RSPQ_BeginOverlayHeader
        RSPQ_DefineCommand Cmd_Mix, 16
    RSPQ_EndOverlayHeader
    RSPQ_EmptySavedState
    .bss
    .align 4
STEPS:  .ds.b 1024      # 128 samples, their sound replaces them
STATE:  .ds.b 16        # Sums, then drifts
    .text
    # a0: samples, a1: steps, a2: sound, a3: state, 16 bytes
    .func Cmd_Mix
Cmd_Mix:
    andi a0, 0xFFFF
    move s0, a3
    li s4, %lo(STATE)
    jal DMAIn
    li t0, DMA_SIZE(16, 1)
    lw t1, %lo(STATE) + 0
    lw t2, %lo(STATE) + 4
    lw t3, %lo(STATE) + 8
    lw t4, %lo(STATE) + 12
    li s1, 32767
NextPart:
    sltiu t0, a0, 129
    bnez t0, 1f
    move s5, a0
    li s5, 128
1:  sub a0, s5
    move s0, a1
    li s4, %lo(STEPS)
    sll t0, s5, 3
    add a1, t0
    jal DMAIn
    addi t0, -1
    li s6, %lo(STEPS)
    li s7, %lo(STEPS)
    sll s3, s5, 2
    add s3, s7
Sample:
    lw t5, 0(s6)
    lw t6, 4(s6)
    add t1, t5
    add t2, t6
    sra t7, t3, 8
    sra t8, t4, 8
    sub t5, t1, t7          # Left
    sub t6, t2, t8          # Right
    sra t7, t5, 2
    sra t8, t6, 2
    add t3, t5
    add t4, t6
    add t3, t7
    add t4, t8
    sra t7, 1
    sra t8, 1
    add t3, t7
    add t4, t8
    addi t7, t5, 0x4000
    addi t7, 0x4000
    srl t7, 16
    bnez t7, CutLeft
    addi t8, t6, 0x4000
CheckRight:
    addi t8, 0x4000
    srl t8, 16
    bnez t8, CutRight
    sh t5, 0(s7)
Put:
    sh t6, 2(s7)
    addi s7, 4
    bne s7, s3, Sample
    addi s6, 8
    move s0, a2
    li s4, %lo(STEPS)
    sll t0, s5, 2
    add a2, t0
    jal DMAOut
    addi t0, -1
    bnez a0, NextPart
    nop
    sw t1, %lo(STATE) + 0
    sw t2, %lo(STATE) + 4
    sw t3, %lo(STATE) + 8
    sw t4, %lo(STATE) + 12
    move s0, a3
    li s4, %lo(STATE)
    jal DMAOut
    li t0, DMA_SIZE(16, 1)
    j RSPQ_Loop
    nop
CutLeft:
    bltz t5, CheckRight
    li t5, -32768
    b CheckRight
    move t5, s1
CutRight:
    bltz t6, Put
    li t6, -32768
    b Put
    move t6, s1
    .endfunc
