"""Interrupts that are requested around EI and HALT, one cycle later in each case. Like irq.py, and compared in the same way.
race.py OUT_DIR"""
import sys, os

SOURCES = [('LYC', 2), ('phase 0', 2), ('phase 2', 2), ('picture', 1), ('timer', 4), ('serial', 8)]
STEPS = 14
def cases():
    for what in 'EI', 'HALT':
        for name, _ in SOURCES:
            for i in range(STEPS): yield f'{name}, {what} {i}'

def rom(color, fast, first={'LYC': 106, 'phase 0': 50, 'phase 2': 101, 'picture': 106, 'timer': 60, 'serial': 248}):
    d = bytearray(0x8000); d[0x100:0x104] = bytes((0, 0xC3, 0x50, 0x01)); d[0x134:0x138] = b'RACE'; d[0x143] = 0x80 if color else 0; d[0x14D] = -sum(d[0x134:0x14D]) - 25 & 255
    for v in 0x40, 0x48, 0x50, 0x58: d[v:v + 3] = bytes((0xE1, 0xD5, 0xC9))      # POP HL, PUSH DE, RET
    c = [0xF3, 0x31, 0xFE, 0xDF]
    for _ in range(fast): c += [0x3E, 0x30, 0xE0, 0x00, 0xAF, 0xE0, 0xFF, 0xE0, 0x0F, 0x3E, 1, 0xE0, 0x4D, 0x10, 0]
    screen = {'LYC': (0x40, 50, 49), 'phase 0': (0x08, 255, 49), 'phase 2': (0x20, 255, 49), 'picture': (0, 255, 143)}
    for sleep in 0, 1:
        for name, ie in SOURCES:
            for i in range(STEPS):
                c += [0xF3, 0xAF, 0xE0, 0x07, 0xE0, 0x41, 0x3E, ie, 0xE0, 0xFF]
                if name in screen:
                    stat, lyc, line = screen[name]; c += [0x3E, lyc, 0xE0, 0x45, 0x3E, stat, 0xE0, 0x41, 0xF0, 0x44, 0xFE, line, 0x20, 0xFA]
                    wait = first[name] - 16; loop = (14 if name == 'phase 0' else 29) if fast & 1 else 0
                elif name == 'timer': c += [0xAF, 0xE0, 0x04, 0x3E, 0xEF, 0xE0, 0x05, 0x3E, 5, 0xE0, 0x07]; wait = first[name] - 14; loop = 0
                else: c += [0xAF, 0xE0, 0x04, 0x3E, 0x55, 0xE0, 0x01, 0x3E, 0x81, 0xE0, 0x02]; wait = 0; loop = first[name]
                at = len(c); c += [0x11, 0, 0, 0xAF, 0xE0, 0x0F]
                if loop: c += [0x06, loop, 0x05, 0x20, 0xFD]     # 4 cycles each time and 1 more
                c += [0] * max(0, wait - (1 if sleep else 0) + i) + ([0xFB, 0, 0x76] if sleep else [0xFB]) + [0x04] * 40
                end = 0x150 + len(c); c[at + 1:at + 3] = [end & 255, end >> 8]
    c += [0x18, 0xFE]; assert len(c) < 0x7E00, len(c); d[0x150:0x150 + len(c)] = bytes(c); return bytes(d)

if __name__ == '__main__':
    for name, color, fast in ('race-gb', 0, 0), ('race-color', 1, 0), ('race-fast', 1, 1): open(os.path.join(sys.argv[1], name + '.gb'), 'wb').write(rom(color, fast))
