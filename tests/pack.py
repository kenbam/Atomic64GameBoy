"""Packs the JSON files of SingleStepTests/sm83 (MIT, f9c30210) for src/sm83.c."""
import json, pathlib, struct, sys

def regs(s):
    return struct.pack('>HH8B', s['pc'], s['sp'], *(s[r] for r in 'afbcdehl'))

out = open(sys.argv[2], 'wb')
for path in sorted(pathlib.Path(sys.argv[1]).glob('*.json')):
    name = path.stem.split()
    op = int(name[-1], 16) | (0xCB00 if len(name) > 1 else 0)
    data = b''
    for t in json.loads(path.read_text()):
        a, b = t['initial'], t['final']
        data += regs(a) + regs(b) + bytes((len(t['cycles']), len(a['ram']), len(b['ram']), 0))
        data += b''.join(struct.pack('>HB', *cell) for cell in a['ram'] + b['ram'])
    data += b'\0' * 28
    data += b'\0' * (-len(data) % 4)
    out.write(struct.pack('>HH', op, len(data) // 4) + data)
