#!/usr/bin/env python3
"""Checks a compiled Black Ops 3 01.00 script before it goes anywhere near the game.

check_script.py <script.gscc> [opcodes.json functions-0100.json] : walks every instruction, looks at every jump, string and
import, and compares every call with the functions the game has. Exit 1 when anything is wrong."""
import collections, json, os, struct, sys
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data')
U4 = {'GetInteger','GetFloat','GetHash32','EvalFieldVariable','EvalFieldVariableRef','ClearFieldVariable','EvalSelfFieldVariable','EvalSelfFieldVariableRef','EvalLevelFieldVariable','EvalLevelFieldVariableRef','GetString','GetIString'}
U1 = {'GetByte','GetNegByte','GetSignedByte','EvalLocalVariableCached','EvalLocalVariableRefCached','VectorConstant','SetWaittillVariableFieldCached','ScriptFunctionCallPointer','ScriptMethodCallPointer','ScriptThreadCallPointer','ScriptMethodThreadCallPointer','EvalLocalVariableCachedDebug','EvalLocalArrayRefCached'}
U2 = {'GetShort','GetUnsignedShort','GetNegUnsignedShort','GetNegShort','Jump','JumpOnTrue','JumpOnFalse','JumpOnTrueExpr','JumpOnFalseExpr','DevblockBegin','JumpBack'}
CALL = {'ScriptFunctionCall','ScriptMethodCall','ScriptThreadCall','ScriptMethodThreadCall','CallBuiltinFunction','CallBuiltinMethod'}
def H(s):
    x = 0x4B9ACE2F
    for c in s.lower().encode(): x = ((x ^ c) * 0x1000193) & 0xffffffff
    return x * 0x1000193 & 0xffffffff
def u16(b, a): return struct.unpack_from('<H', b, a)[0]
def u32(b, a): return struct.unpack_from('<I', b, a)[0]
def check(b, ops, game=None, names={}):
    bad = []; used = collections.Counter(); strings = set(); calls = set()
    nm = lambda h: names.get(h, '%08x' % h)
    if len(b) < 0x48 or b[:8] != bytes.fromhex('804753430d0a001b'): return ['not a 01.00 script'], used, {}
    code, code_len = u32(b, 0x14), u32(b, 0x30); ex, im, st = u32(b, 0x20), u32(b, 0x24), u32(b, 0x18); nst, nex, nim = struct.unpack_from('<HHH', b, 0x38)
    if code + code_len > len(b): return ['the code goes past the end'], used, {}
    rows = [struct.unpack_from('<IIIIBB', b, ex + 20 * i) for i in range(nex)]; own = {(r[2], r[3]): r[4] for r in rows}
    starts = sorted(r[1] for r in rows)
    for s, e in zip(starts, starts[1:] + [code + code_len]):
        p = s; at = set(); jumps = []; last = None
        if s % 8: bad.append('function at %x is not aligned' % s)
        while p + 1 < e:
            p += p & 1; q = p; o = ops.get(u16(b, p))
            if o is None:
                if any(b[p:e]) : bad.append('unknown instruction %04x at %x' % (u16(b, p), p))
                break
            if last == 'End' and not any(j >= p for j in jumps) : break
            p += 2; at.add(q); used[o] += 1; last = o
            if o in ('SafeCreateLocalVariables',):
                c = b[p]; p += 1
                for _ in range(c): p = (p + 3) & ~3; p += 5
            elif o in U4:
                p = (p + 3) & ~3
                if 'String' in o: strings.add(p)
                p += 4
            elif o in U1: p += 1
            elif o in U2:
                p = (p + 1) & ~1; d = struct.unpack_from('<h', b, p)[0]; p += 2
                if 'Jump' in o or 'Dev' in o: jumps.append(p + d)
            elif o in CALL: calls.add(q); p += 1; p = (p + 7) & ~7; p += 8
            elif o == 'GetFunction': calls.add(q); p = (p + 7) & ~7; p += 8
            elif o == 'Switch': p = (p + 3) & ~3; sw = p + 4 + struct.unpack_from('<i', b, p)[0]; p += 4; jumps.append(('switch', sw))
            elif o == 'EndSwitch':
                p = (p + 3) & ~3; n = u32(b, p); p += 4
                for _ in range(n):
                    p += 4; d = struct.unpack_from('<i', b, p)[0]; p += 4; jumps.append(p + d)
            elif o == 'GetVector': p = (p + 3) & ~3; p += 12
        jumps2 = [j for j in jumps if not isinstance(j, tuple)]
        for j in jumps2:
            if j not in at and j + (j & 1) not in at: bad.append('jump to the middle of something: %x in the function at %x' % (j, s))
        if last not in ('End', 'Return'): bad.append('function at %x has no end' % s)
    refs = set(); p = st
    for _ in range(nst):
        off, n = u32(b, p), b[p + 4]; p += 8
        if off >= len(b) or b.find(b'\0', off) < 0: bad.append('string outside the file')
        for _ in range(n): refs.add(u32(b, p)); p += 4
    if refs != strings: bad.append('%d strings in the code, %d in the table, %d differ' % (len(strings), len(refs), len(strings ^ refs)))
    seen = set(); missing = collections.OrderedDict(); p = im
    for _ in range(nim):
        f, ns, n, par, fl = struct.unpack_from('<IIHBB', b, p); p += 12
        for _ in range(n): seen.add(u32(b, p)); p += 4
        kind = fl & 0xf; plain = fl & 0x20
        if (f, ns) in own:
            if kind != 1 and par > own[f, ns]: bad.append('own function %s gets %d values, takes %d' % (nm(f), par, own[f, ns]))
        elif game:
            if plain and f in game['b']:
                if kind != 1 and not any(lo <= par <= hi for lo, hi in game['b'][f]): missing[(f, ns, par)] = '%s gets %d values, takes %s' % (nm(f), par, ' or '.join('%d to %d' % tuple(x) for x in game['b'][f]))
            elif plain and f in game['p']: pass      # not in the tables, but the game's own scripts call it
            elif (f, ns) in game['e'] or (f, ns) in game['c']:
                most = game['e'].get((f, ns), game['c'].get((f, ns)))
                if kind != 1 and par > most: missing[(f, ns, par)] = '%s::%s gets %d values, %s %d' % (nm(ns), nm(f), par, 'takes' if (f, ns) in game['e'] else 'the game itself gives at most', most)
            else: missing[(f, ns)] = '%s::%s x%d is not in the game' % (nm(ns), nm(f), n)
    if seen != calls: bad.append('%d calls in the code, %d in the table, %d differ' % (len(calls), len(seen), len(calls ^ seen)))
    return bad, used, missing
def load(ops=None, functions=None):
    o = {int(k, 16): v for k, v in json.load(open(ops or os.path.join(HERE, 'opcodes-0100.json'))).items()}
    j = json.load(open(functions or os.path.join(HERE, 'functions-0100.json')))
    pairs = lambda d: {tuple(int(x, 16) for x in k.split(':')): v for k, v in d.items()}
    return o, {'b': {int(k, 16): v for k, v in j['builtins'].items()}, 'p': {int(k, 16) for k in j['plain']}, 'e': pairs(j['exports']), 'c': pairs(j['called'])}
if __name__ == '__main__':
    ops, game = load(); names = {}
    for f in sys.argv[2:]:
        import re
        for w in set(re.findall(r'[A-Za-z_]\w*', open(f, encoding='utf-8', errors='replace').read())): names[H(w)] = w.lower()
    b = open(sys.argv[1], 'rb').read(); bad, used, missing = check(b, ops, game, names)
    print(len(b), 'bytes,', sum(used.values()), 'instructions,', len(used), 'kinds')
    for x in bad[:20]: print('BAD', x)
    for x in missing.values(): print('MISSING', x)
    sys.exit(bool(bad or missing))
