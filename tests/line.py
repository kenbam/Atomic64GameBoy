"""Writes Game Boy programs of our own that look at the times of the LCD: line.py FOLDER

time: switches the LCD on, waits a number of cycles, reads a register, 1,024 times. Shows the values as a picture.
write: writes to the scroll registers in a different cycle of each line. The picture shows from which one on it is too late.
"""
import os, sys

DELAY, RESULTS = 256, 1024

def header(data, color):
    data[0x100:0x104] = bytes((0, 0xC3, 0x50, 0x01)); data[0x134:0x150] = bytes(28); data[0x134:0x138] = b'LINE'
    data[0x143] = 0xC0 if color else 0; data[0x14D] = -sum(data[0x134:0x14D]) - 25 & 255
    return bytes(data)
def fast(): return [0x3E, 0x30, 0xE0, 0x00, 0x3E, 0x01, 0xE0, 0x4D, 0x10, 0x00]
def colors():
    out = [0x3E, 0xE4, 0xE0, 0x47, 0x3E, 0x80, 0xE0, 0x68]
    for c in (0x7FFF, 0x5294, 0x294A, 0x0000): out += [0x3E, c & 255, 0xE0, 0x69, 0x3E, c >> 8, 0xE0, 0x69]
    return out
def fill(to, size, source=None):
    if source is None: return [0x21, to & 255, to >> 8, 0x01, size & 255, size >> 8, 0xAF, 0x22, 0x0B, 0x78, 0xB1, 0x20, 0xF9]
    return [0x21, source & 255, source >> 8, 0x11, to & 255, to >> 8, 0x01, size & 255, size >> 8, 0x2A, 0x12, 0x13, 0x0B, 0x78, 0xB1, 0x20, 0xF8]
OFF = [0xF0, 0x44, 0xFE, 144, 0x20, 0xFA, 0xAF, 0xE0, 0x40]

START = [0xF3, 0x31, 0xFE, 0xFF] + OFF
# Program, STAT, which says what asks for an interrupt, and LYC
READS = [(bytes((0xF0, reg, 0xC9)), stat, 255) for reg, stat in ((0x44, 0), (0x41, 0), (0x0F, 0x08), (0x0F, 0x20))]
def stat_writes(line): return [(bytes((0xAF, 0xE0, 0x41, 0xF0, 0x0F, 0xC9)), stat, lyc) for stat, lyc in ((0, 255), (0, line + 1), (0x20, 255), (0x40, line + 1))]     # Writes 0 to STAT, reads the requests
SLED = 0x3000

def time(color, double, line, scroll=0, reads=READS):
    data = bytearray(0x8000); code = START + (fast() if double else []) + [0x3E, scroll, 0xE0, 0x43, 0xAF, 0xE0, 0x42, 0xE0, 0xFF, 0xE0, 0x80]
    code += fill(0x8000, 0x2000) + fill(0xFE00, 0xA0) + [0x11, 0x00, 0xC0]       # DE: results. FF80: the delay
    loops = line * 114 * (2 if double else 1) // 7 + 1
    for i, (_, stat, lyc) in enumerate(reads):
        again = len(code); after = 0x150 + again + 41
        code += [0xAF, 0xE0, 0x40, 0x3E, stat, 0xE0, 0x41, 0x3E, lyc, 0xE0, 0x45, 0x01, after & 255, after >> 8, 0xC5, 0x0E, 0]
        code += [0x21, loops & 255, loops >> 8, 0x3E, 0x91, 0xE0, 0x40, 0x2B, 0x7C, 0xB5, 0x20, 0xFB]
        code += [0xAF, 0xE0, 0x0F, 0xF0, 0x80, 0x2F, 0x6F, 0x26, (SLED >> 8) + i * 2, 0xE9]
        while len(code) - again < 41: code.append(0)
        code += [0x12, 0x13, 0xF0, 0x80, 0x3C, 0xE0, 0x80, 0x20]; code.append(again - len(code) - 1 & 255)
    code += [0xAF, 0xE0, 0x40, 0xE0, 0x43] + fill(0x8000, RESULTS, 0xC000)
    at = 0x1000; data[at:at + 18 * 32] = bytes((i // 32 * 20 + i % 32) & 63 for i in range(18 * 32))
    code += fill(0x9800, 18 * 32, at) + colors() + [0x3E, 0x91, 0xE0, 0x40, 0x18, 0xFE]
    for i, (program, _, _) in enumerate(reads): data[SLED + i * 512 + DELAY:SLED + i * 512 + DELAY + len(program)] = program
    data[0x150:0x150 + len(code)] = bytes(code); assert len(code) < 0xE00
    return header(data, color)

# STAT, LYC, IE, line: when does the CPU take the interrupt
TAKEN = [(s, y, 2, l) for l in (0, 1, 2, 142) for s, y in ((0x08, 255), (0x20, 255), (0x40, l + 1), (0x40, l))]
TAKEN += [(0x20, 255, 2, 143), (0x10, 255, 2, 143), (0x40, 144, 2, 143), (0, 255, 1, 143), (0x40, 153, 2, 152), (0x40, 0, 2, 152), (0x40, 0, 2, 153), (0x20, 255, 2, 153), (0x08, 255, 2, 153)]
def taken(color, double):
    data = bytearray(0x8000); data[0x40:0x43] = data[0x48:0x4B] = bytes((0xE1, 0x7D, 0xC9))      # The place in the row of NOPs
    code = START + (fast() if double else []) + [0xAF, 0xE0, 0x43, 0xE0, 0x42] + fill(0x8000, 0x2000) + fill(0xFE00, 0xA0) + fill(0xC000, RESULTS) + [0x11, 0x00, 0xC0]
    for stat, lyc, ie, line in TAKEN:
        loops = max(1, line * 114 * (2 if double else 1) // 7 - 1); begin = len(code)
        code += [0xAF, 0xE0, 0x40, 0x3E, stat, 0xE0, 0x41, 0x3E, lyc, 0xE0, 0x45, 0x3E, ie, 0xE0, 0xFF, 0x01, 0, 0, 0xC5]; ret = len(code) - 3
        code += [0x21, loops & 255, loops >> 8, 0x3E, 0x91, 0xE0, 0x40, 0x2B, 0x7C, 0xB5, 0x20, 0xFB, 0xAF, 0xE0, 0x0F, 0xFB, 0xC3, SLED & 255, SLED >> 8]
        after = 0x150 + len(code); code[ret], code[ret + 1] = after & 255, after >> 8
        code += [0x12, 0x13]
    code += [0xAF, 0xE0, 0x40, 0xE0, 0xFF] + fill(0x8000, RESULTS, 0xC000)
    at = 0x1000; data[at:at + 18 * 32] = bytes((i // 32 * 20 + i % 32) & 63 for i in range(18 * 32))
    code += fill(0x9800, 18 * 32, at) + colors() + [0x3E, 0x91, 0xE0, 0x40, 0x18, 0xFE]
    data[SLED + 255:SLED + 260] = bytes((0xF3, 0x3E, 0xFF, 0xC9, 0))      # Nothing came
    data[0x150:0x150 + len(code)] = bytes(code); assert len(code) < 0xE00, len(code)
    return header(data, color)

WRITES = ((0x42, 77, 0), (0x43, 37, 0), (0x43, 32, 0), (0x47, 0x1B, 0xE4), (0x43, 4, 7), (0x43, 7, 4), (0x43, 0, 3), (0x43, 1, 2))      # Register, new value, old value
def write(color, reg, value, old):
    """Line y writes in cycle 14 + y % 24 or so of the line, and sets the old value again at its end."""
    data = bytearray(0x8000)
    for t in range(256):
        for y in range(8): data[0x7000 + t * 16 + y * 2] = t * 37 + y * 73 & 255; data[0x7001 + t * 16 + y * 2] = (t * 91 ^ y * 29) & 255
    data[0x6C00:0x7000] = bytes(i * 7 + (i >> 5) & 255 for i in range(1024))
    code = START + [0x3E, old, 0xE0, reg] + fill(0xFE00, 0xA0) + fill(0x8000, 0x1000, 0x7000) + fill(0x9800, 1024, 0x6C00) + colors()
    code += [0xAF, 0xE0, 0xFF, 0x3E, 0x91, 0xE0, 0x40]; frame = 0x150 + len(code)
    for y in range(144):
        d = 14 + y % 24; code += [0] * d + [0x3E, value, 0xE0, reg] + [0] * (114 - 10 - d) + [0x3E, old, 0xE0, reg]
    # Ten lines: 1,140 cycles with the jump back
    code += [0x06, 0xFF, 0x05, 0x20, 0xFD] + [0] * (1140 - 4 - 2 - 4 * 255 + 1) + [0xC3, frame & 255, frame >> 8]
    data[0x150:0x150 + len(code)] = bytes(code); assert 0x150 + len(code) < 0x6C00, len(code)
    return header(data, color)

if __name__ == '__main__':
    for kind, color, double in (('', 0, 0), ('-color', 1, 0), ('-fast', 1, 1)):
        open(os.path.join(sys.argv[1], f'line-taken{kind}.gb' + 'c' * color), 'wb').write(taken(color, double))
        for line in (0, 142, 151, 153): open(os.path.join(sys.argv[1], f'line-time{kind}-{line}.gb' + 'c' * color), 'wb').write(time(color, double, line))
        for line in (2, 142, 151): open(os.path.join(sys.argv[1], f'line-stat{kind}-{line}.gb' + 'c' * color), 'wb').write(time(color, double, line, 0, stat_writes(line)))
        for scroll in range(1, 8): open(os.path.join(sys.argv[1], f'line-time{kind}-scroll{scroll}.gb' + 'c' * color), 'wb').write(time(color, double, 2, scroll))
        if not double:
            for i, (r, v, o) in enumerate(WRITES): open(os.path.join(sys.argv[1], f'line-write{kind}-{i}.gb' + 'c' * color), 'wb').write(write(color, r, v, o))
