"""Writes Game Boy programs of our own that try a bank controller: cart.py FOLDER

Each one carries out random writes to the controller and the cartridge memory, reads in between, and shows the bytes it
read as a picture. Two emulators that agree show the same picture. Reads that hit no memory are left out: they give
whatever is left on the bus, and that differs between cartridges.
"""
import os, random, sys

RESULTS = 1024
SCRIPT, READ, CODE, MAP = 0xC000, 0xD800, 0xDC00, 0xDD00

def program(double):
    out, labels, jumps = [], {}, []
    def op(*b): out.extend(b)
    def at(name): labels[name] = len(out)
    def jr(code, name): out.extend((code, 0)); jumps.append((len(out) - 1, name))
    op(0x21, SCRIPT & 255, SCRIPT >> 8, 0x11, READ & 255, READ >> 8)
    at('next'); op(0x2A, 0xB7); jr(0x28, 'read'); op(0x3D); jr(0x28, 'write'); op(0x3D); jr(0x28, 'wait'); jr(0x18, 'end')
    at('read'); op(0x2A, 0x4F, 0x2A, 0x47, 0x23, 0x0A, 0x12, 0x13); jr(0x18, 'next')
    at('write'); op(0x2A, 0x4F, 0x2A, 0x47, 0x2A, 0x02); jr(0x18, 'next')
    at('wait'); op(0x2A, 0x4F, 0x23, 0x23)
    at('again'); op(0xD5, 0x11, 9362 & 255, 9362 >> 8)          # A sixteenth of a second at the slow speed
    at('count'); op(0x1B, 0x7A, 0xB3); jr(0x20, 'count'); op(0xD1, 0x0D); jr(0x20, 'again'); jr(0x18, 'next')
    at('end'); op(0xF0, 0x44, 0xFE, 144); jr(0x20, 'end'); op(0xAF, 0xE0, 0x40)
    for source, to, size in ((READ, 0x8000, RESULTS), (MAP, 0x9800, 18 * 32)):
        name = 'copy%x' % to
        op(0x21, source & 255, source >> 8, 0x11, to & 255, to >> 8, 0x01, size & 255, size >> 8)
        at(name); op(0x2A, 0x12, 0x13, 0x0B, 0x78, 0xB1); jr(0x20, name)
    op(0x3E, 0xE4, 0xE0, 0x47, 0xAF, 0xE0, 0x42, 0xE0, 0x43)
    op(0x3E, 0x80, 0xE0, 0x68)
    for c in (0x7FFF, 0x5294, 0x294A, 0x0000): op(0x3E, c & 255, 0xE0, 0x69, 0x3E, c >> 8, 0xE0, 0x69)
    op(0x3E, 0x91, 0xE0, 0x40, 0x18, 0xFE)
    for place, name in jumps: out[place] = (labels[name] - place - 1) & 255
    assert len(out) <= MAP - CODE
    return bytes(out)

class Cart:
    """Knows only which reads hit memory."""
    def __init__(self, kind, r): self.kind, self.r, self.on, self.select, self.map = kind, r, False, 0, True
    def control(self):
        r, k = self.r, self.kind; v = r.randrange(256)
        if k == 'mbc2':
            a = r.randrange(0x4000)
            if not a & 0x100: v = r.choice((10, 10, 10, v)); self.on = v & 15 == 10
            return a, v
        a = r.choice((0x0000, 0x2000, 0x2000, 0x4000, 0x4000, 0x6000)) + r.randrange(0x2000)
        if k == 'mbc5' and 0x2000 <= a < 0x4000 and r.random() < .3: v = r.choice((0, 1))
        if a < 0x2000: v = r.choice((10, 10, 10, 0x1A, v)); self.on = (v if k == 'mbc5' else v & 15) == 10
        if k in ('mbc3', 'clock') and a >> 13 == 2: v = r.choice((0, 1, 2, 3) + ((8, 9, 10, 11, 12) * 2 if k == 'clock' else ())); self.select = v
        if k == 'clock' and a >> 13 == 3: v &= 1
        return a, v

def script(kind, seed):
    r = random.Random(seed); c = Cart(kind, r); ops, reads, waits = [], 0, 0
    places = [r.randrange(0xA000, 0xC000) for _ in range(6)] + [0xA000, 0xBFFF]
    def add(*o): ops.append(o)
    while len(ops) < 1500 and reads < RESULTS:
        x = r.random()
        if x < .45: add(1, *c.control())
        elif x < .60: add(1, r.choice(places), r.randrange(256))        # Also while the memory is off
        elif x < .75 and c.on: add(0, r.choice(places), 0); reads += 1
        elif kind == 'clock' and x > .97 and waits < 300: n = r.choice((1, 3, 16, 17, 33)); waits += n; add(2, n, 0)
        elif kind == 'clock' and x > .93 and c.on and waits < 300:      # Close to the end of a minute, an hour, a day, and all days
            for reg, v in ((8, r.choice((57, 58, 59, 62))), (9, r.choice((58, 59, 63))), (10, r.choice((22, 23, 31))), (11, r.choice((254, 255))), (12, r.choice((0, 1, 0x81, 0x40)))):
                add(1, 0x4000, reg); add(1, 0xA000, v)
            add(2, 33, 0); waits += 33; add(1, 0x6000, 0); add(1, 0x6000, 1)
            for reg in range(8, 13): add(1, 0x4000, reg); add(0, 0xA000, 0); reads += 1
        else: add(0, r.randrange(0x8000), 0); reads += 1
    out = b''.join(bytes((t, a & 255, a >> 8, v)) for t, a, v in ops) + b'\3'
    assert len(out) <= READ - SCRIPT, len(out)
    return out

def rom(name, kind, number, banks, ram, seed, double=False, multi=False):
    r = random.Random(seed + 1000); data = bytearray(r.randbytes(banks * 0x4000))
    start = [0xF3, 0x31, 0xFE, 0xFF]
    if double: start += [0x3E, 0x30, 0xE0, 0x00, 0x3E, 0x01, 0xE0, 0x4D, 0x10, 0x00]     # No buttons, they would stop the change
    parts = [(SCRIPT, script(kind, seed)), (CODE, program(double)), (MAP, bytes((i // 32 * 20 + i % 32) & 63 for i in range(18 * 32)))]
    at = 0x200
    for to, block in parts:
        start += [0x21, at & 255, at >> 8, 0x11, to & 255, to >> 8, 0x01, len(block) & 255, len(block) >> 8, 0x2A, 0x12, 0x13, 0x0B, 0x78, 0xB1, 0x20, 0xF8]
        data[at:at + len(block)] = block; at += len(block)
    start += [0xC3, CODE & 255, CODE >> 8]
    data[0x150:0x150 + len(start)] = bytes(start); assert at < 0x4000
    data[0x100:0x104] = bytes((0, 0xC3, 0x50, 0x01))
    data[0x134:0x150] = bytes(28); data[0x134:0x138] = b'CART'
    data[0x143] = 0xC0 if double else 0; data[0x147] = number; data[0x148] = banks.bit_length() - 2; data[0x149] = ram
    data[0x14D] = -sum(data[0x134:0x14D]) - 25 & 255
    if multi: data[0x40104:0x40134] = data[0x104:0x134]         # The sign of a cartridge with several games
    return bytes(data)

CARTS = [('mbc1', 'mbc1', 3, 32, 3, 1), ('mbc1-big', 'mbc1', 3, 128, 2, 2), ('mbc1-2k', 'mbc1', 3, 8, 1, 3), ('mbc1-multi', 'mbc1', 3, 64, 2, 4, False, True),
         ('mbc2', 'mbc2', 6, 16, 0, 5), ('mbc2-b', 'mbc2', 6, 4, 0, 6), ('mbc3', 'mbc3', 0x13, 128, 3, 7), ('mbc3-clock', 'clock', 0x10, 64, 3, 8), ('mbc3-clock-b', 'clock', 0x10, 64, 3, 9),
         ('mbc3-clock-fast', 'clock', 0x10, 64, 3, 10, True), ('mbc30', 'clock', 0x10, 256, 5, 11), ('mbc5', 'mbc5', 0x1B, 256, 4, 12), ('mbc5-small', 'mbc5', 0x1B, 32, 2, 13)]
if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for c in CARTS:
        ops = script(c[1], c[5]); print(c[0], 'reads', sum(ops[i] == 0 for i in range(0, len(ops) - 1, 4)), 'of', len(ops) // 4)
        open(os.path.join(sys.argv[1], 'cart-%s.gb%s' % (c[0], 'c' if len(c) > 6 and c[6] else '')), 'wb').write(rom(*c))
