"""How much of each file in asm/ still comes from gb64: origin.py GB64_ASM_FOLDER

Counts lines with content. A line is from gb64 if a comparison of both files keeps it."""
import difflib, glob, os, sys
def lines(p): return [' '.join(l.split('#')[0].split()) for l in open(p, errors='replace')]
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'asm'); theirs = ours = 0
for p in sorted(glob.glob(here + '/*.s') + glob.glob(here + '/*.inc')):
    a = [l for l in lines(p) if l]; q = os.path.join(sys.argv[1], os.path.basename(p)); b = [l for l in lines(q) if l] if os.path.exists(q) else []
    same = sum(m.size for m in difflib.SequenceMatcher(None, b, a, False).get_matching_blocks()); theirs += same; ours += len(a) - same
    print(f'{os.path.basename(p):24} {same:5} from gb64 {len(a) - same:5} ours')
print(f'{"together":24} {theirs:5} from gb64 {ours:5} ours')
