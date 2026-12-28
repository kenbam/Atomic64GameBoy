"""The exact cycle of each interrupt. The CPU runs NOPs or sleeps, HL is the address that it was at.
Compare with src/trace.c (INTERRUPTS=1) and tests/reference.c (interrupts).
irq.py OUT_DIR"""
import sys, os

# Name, STAT, LYC, IE, the line to wait for
SCREEN = [('LYC 50', 0x40, 50, 2, 49), ('LYC 1', 0x40, 1, 2, 0), ('LYC 143', 0x40, 143, 2, 142), ('LYC 144', 0x40, 144, 2, 143), ('LYC 145', 0x40, 145, 2, 144),
          ('LYC 153', 0x40, 153, 2, 152), ('LYC 0', 0x40, 0, 2, 152), ('phase 0', 0x08, 255, 2, 49), ('phase 2', 0x20, 255, 2, 49), ('phase 2, line 0', 0x20, 255, 2, 152),
          ('phase 2, line 144', 0x20, 255, 2, 143), ('phase 1', 0x10, 255, 2, 143), ('picture', 0, 255, 1, 143)]
TIMER = [(tac, start) for tac in (5, 6, 7, 4) for start in (0xF8, 0xFD, 0xFF)]

def cases():
    for asleep in 0, 1:
        for name, *_ in SCREEN: yield name + (', asleep' if asleep else '')
        for tac, start in TIMER: yield f'timer {tac} from {start:02X}' + (', asleep' if asleep else '')
        for sc in 0x81, 0x83: yield f'serial {sc:02X}' + (', asleep' if asleep else '')

def rom(color, fast):
    d = bytearray(0x8000); d[0x100:0x104] = bytes((0, 0xC3, 0x50, 0x01)); d[0x134:0x137] = b'IRQ'; d[0x143] = 0x80 if color else 0; d[0x14D] = -sum(d[0x134:0x14D]) - 25 & 255
    for v in 0x40, 0x48, 0x50, 0x58: d[v:v + 3] = bytes((0xE1, 0xD5, 0xC9))      # POP HL, PUSH DE, RET
    c = [0xF3, 0x31, 0xFE, 0xDF]
    for _ in range(fast): c += [0x3E, 0x30, 0xE0, 0x00, 0xAF, 0xE0, 0xFF, 0xE0, 0x0F, 0x3E, 1, 0xE0, 0x4D, 0x10, 0]     # Twice is normal speed again
    def case(before, wait, enable, length, asleep):
        c.extend([0xF3, 0xAF, 0xE0, 0x07, 0xE0, 0x41] + before)
        if wait is not None: c.extend([0xF0, 0x44, 0xFE, wait, 0x20, 0xFA])
        at = len(c); c.extend([0x11, 0, 0, 0x3E, enable, 0xE0, 0xFF, 0xAF, 0xE0, 0x0F, 0xFB, 0] + ([0x76, 0] if asleep else [0] * length)); end = 0x150 + len(c)
        c[at + 1:at + 3] = [end & 255, end >> 8]
    for asleep in 0, 1:
        for _, stat, lyc, ie, line in SCREEN: case([0x3E, lyc, 0xE0, 0x45, 0x3E, stat, 0xE0, 0x41], line, ie, 260 << (fast & 1), asleep)
        for tac, start in TIMER:        # The time to the overflow is known up to a tick of the slowest
            tick = {4: 256, 5: 4, 6: 16, 7: 64}[tac]; case([0x3E, 0x20, 0xE0, 0x06, 0x3E, start, 0xE0, 0x05, 0x3E, tac, 0xE0, 0x07], None, 4, min((256 - start) * tick, 700) + 8, asleep)
        for sc in 0x81, 0x83: case([0x3E, 0x55, 0xE0, 0x01, 0x3E, sc, 0xE0, 0x02], None, 8, 1040, asleep)
    c += [0x18, 0xFE]; assert len(c) < 0x7E00, len(c); d[0x150:0x150 + len(c)] = bytes(c); return bytes(d)

if __name__ == '__main__':
    for name, color, fast in ('irq-gb', 0, 0), ('irq-color', 1, 0), ('irq-fast', 1, 1), ('irq-back', 1, 2): open(os.path.join(sys.argv[1], name + '.gb'), 'wb').write(rom(color, fast))
