#!/usr/bin/env python3
"""check_script.py has to accept the menu and refuse damaged copies of it. check_script_test.py <menu.gscc>"""
import os, random, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
from check_script import check, load, u16, u32
ops, game = load(); b = open(sys.argv[1], 'rb').read()
bad, used, missing = check(b, ops, game); assert not bad and not missing, (bad[:3], list(missing.values())[:3])
assert check(b[:7] + b'\x1c' + b[8:], ops, game)[0], 'another version'
random.seed(3); im, st, ex = u32(b, 0x24), u32(b, 0x18), u32(b, 0x20); n = u16(b, 0x3c); rows = []; p = im
for _ in range(n): rows.append(p); p += 12 + 4 * u16(b, p + 8)
def with_(at, data): return b[:at] + data + b[at + len(data):]
tries = {'an unknown function': lambda: with_(random.choice(rows), struct.pack('<I', random.getrandbits(32))),
         'too many values': lambda: with_(random.choice([r for r in rows if b[r + 11] & 15 != 1 and u32(b, r) in game['b'] and max(x[1] for x in game['b'][u32(b, r)]) < 100]) + 10, b'\xc8'),
         'too many values for a script function': lambda: with_(random.choice([r for r in rows if b[r + 11] & 15 != 1 and game['e'].get((u32(b, r), u32(b, r + 4)), 255) < 100]) + 10, b'\xc8'),
         'a call at the wrong place': lambda: with_(random.choice(rows) + 12, struct.pack('<I', random.randrange(0x100, len(b)))),
         'a string at the wrong place': lambda: with_(st + 8, struct.pack('<I', random.randrange(0x100, len(b)))),
         'an unknown instruction': lambda: with_(u32(b, ex + 20 * random.randrange(u16(b, 0x3a)) + 4), b'\xff\xff')}
for what, make in tries.items():
    for _ in range(3):
        r = check(make(), ops, game); assert r[0] or r[2], what
    print('refused:', what)
print('all good')
