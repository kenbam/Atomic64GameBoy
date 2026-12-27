# Saves the 64-bit registers of the caller, runCPU keeps only 32 bits of them.
    .set noreorder
    .global cpu_run
    .ent cpu_run
cpu_run:
    addiu $sp, $sp, -112
    sd $ra, 32($sp)
    sd $s0, 40($sp)
    sd $s1, 48($sp)
    sd $s2, 56($sp)
    sd $s3, 64($sp)
    sd $s4, 72($sp)
    sd $s5, 80($sp)
    sd $s6, 88($sp)
    sd $s7, 96($sp)
    jal runCPU
    sd $fp, 104($sp)
    ld $ra, 32($sp)
    ld $s0, 40($sp)
    ld $s1, 48($sp)
    ld $s2, 56($sp)
    ld $s3, 64($sp)
    ld $s4, 72($sp)
    ld $s5, 80($sp)
    ld $s6, 88($sp)
    ld $s7, 96($sp)
    ld $fp, 104($sp)
    jr $ra
    addiu $sp, $sp, 112
    .end cpu_run
