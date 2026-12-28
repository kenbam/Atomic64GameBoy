"""Reads each register from FF01 to FFFF, writes 0 and reads it, writes FF and reads it. The LCD is off.
Compare the values of A with src/trace.c and tests/reference.c.
regs.py OUT_DIR"""
import sys, os

SKIP = 0x00, 0x46, 0x50, 0x55, 0x40       # The joypad has tests/sleep.py, the others start or end something

def rom(color):
    d = bytearray(0x8000); d[0x100:0x104] = bytes((0, 0xC3, 0x50, 0x01)); d[0x134:0x138] = b'REGS'; d[0x143] = 0x80 if color else 0; d[0x14D] = -sum(d[0x134:0x14D]) - 25 & 255
    c = [0xF3, 0x31, 0xFE, 0xDF, 0xF0, 0x44, 0xFE, 144, 0x20, 0xFA, 0xAF, 0xE0, 0x40]
    for r in range(256):
        if r in SKIP or 0x80 <= r < 0xFF: continue
        c += [0xF0, r, 0xAF, 0xE0, r, 0xF0, r, 0x3E, 0xFF, 0xE0, r, 0xF0, r]
    c += [0x18, 0xFE]; d[0x150:0x150 + len(c)] = bytes(c); return bytes(d)

for color in 0, 1: open(os.path.join(sys.argv[1], f'regs-{color}.gb'), 'wb').write(rom(color))
