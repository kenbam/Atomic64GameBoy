"""Writes to the registers of the timer at each moment around a step and an overflow of TIMA, then reads TIMA and the requests.
Compare all registers and cycles with src/trace.c and tests/reference.c.
timer.py OUT_DIR"""
import sys, os

SLIDE = 0x7000      # 0x7FF NOPs, then RET
WRITES = (7, 0), (7, 5), (7, 4), (7, 6), (4, 0), (5, 0x42), (6, 0x37)     # Register from FF00 and value

def rom(color):
    d = bytearray(0x8000); d[0x100:0x104] = bytes((0, 0xC3, 0x50, 0x01)); d[0x134:0x139] = b'TIMER'; d[0x143] = 0x80 if color else 0; d[0x14D] = -sum(d[0x134:0x14D]) - 25 & 255
    d[SLIDE + 0x7FF] = 0xC9; c = [0xF3, 0x31, 0xFE, 0xDF]
    for tac, period in (5, 4), (6, 16), (7, 64), (4, 256):
        for r, v in WRITES:
            for i in range(24):
                nops = i * max(1, period // 8) + (i % 3 if period > 16 else 0); to = SLIDE + 0x7FF - nops
                c += [0xAF, 0xE0, 7, 0x3E, 0x20, 0xE0, 6, 0x3E, 0xFE, 0xE0, 5, 0x3E, tac, 0xE0, 7, 0xAF, 0xE0, 4, 0xE0, 0x0F]
                c += [0xCD, to & 255, to >> 8, 0x3E, v, 0xE0, r, 0xF0, 5, 0xF0, 0x0F, 0xF0, 5, 0xF0, 7]
    c += [0x18, 0xFE]; assert len(c) < SLIDE - 0x150, len(c); d[0x150:0x150 + len(c)] = bytes(c); return bytes(d)

if __name__ == '__main__':
    for color in 0, 1: open(os.path.join(sys.argv[1], f'timer-{color}.gb'), 'wb').write(rom(color))
