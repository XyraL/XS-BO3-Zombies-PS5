#!/usr/bin/env python3
"""crash_log.py <ps5-log.txt> <bo3-loader log> <menu.gscc>: explains a crash of Black Ops 3 from the PS5's system log.
Only prints the lines of the crash and what its numbers mean, never the whole log."""
import bisect, glob, json, os, re, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); log, loader, menu = sys.argv[1:4]; sys.argv = [sys.argv[0], menu]
sys.path.insert(0, HERE)
import script_parts as o
t = open(loader, encoding='utf-8', errors='replace').read()
base = int(re.findall(r'just before writing: base (0x[0-9a-f]+)', t)[-1], 16); ours = int(re.findall(r'memory from the game: (0x[0-9a-f]+)', t)[-1], 16)
P = {int(k, 16): int(v, 16) for k, v in json.load(open(os.path.join(HERE, '..', 'data', 'places-0100.json'))).items()}; at = sorted(P)
size = len(o.b); starts = {v: k for k, v in o.fn.items()}; order = sorted(starts)
def mean(v):
    if ours <= v < ours + size:
        p = v - ours; i = bisect.bisect_right(order, p) - 1
        if i < 0: return 'our script, before its code (+%x)' % p
        f = starts[order[i]]; q = p - order[i]; near = [x for x in o.walk(f) if x[0] <= q][-4:]
        return 'OUR SCRIPT: %s +%x, last instructions: %s' % (f, q, '; '.join('%s%s' % (x[2], ' ' + str(x[3]) if x[3] is not None else '') for x in near))
    if base <= v < base + 0x10000000:
        r = v - base; i = bisect.bisect_right(at, r) - 1; s = 'game +%x' % r
        if i >= 0 and r - at[i] < 0x3000: s += ', %x after the start of %s' % (r - at[i], o.names.get(P[at[i]], '%08x' % P[at[i]]))
        return s
    if v < 1 << 32 and v in o.names and v > 0xffff: return 'the name "%s"' % o.names[v]
L = open(log, encoding='utf-8', errors='replace').read().splitlines()
hit = [i for i, x in enumerate(L) if re.search(r'fatal signal|SIGSEGV|SIGILL|SIGBUS|SIGABRT|fault address|script (runtime )?error|Com_Error|coredump', x, re.I)]
if not hit: print('no crash in this log,', len(L), 'lines'); sys.exit(1)
lines = sorted({j for i in hit for j in range(max(0, i - 4), min(len(L), i + 60))})
for j in lines:
    x = L[j]
    if re.search(r'serial|idps|psid|openpsid|mac ?addr|account|onlineid|user ?name|ssid|\b\d+\.\d+\.\d+\.\d+\b', x, re.I): continue
    print(x[:220])
    for w in dict.fromkeys(re.findall(r'(?<![0-9a-fA-F])(?:0x)?([0-9a-fA-F]{8,16})(?![0-9a-fA-F])', x)):
        m = mean(int(w, 16))
        if m: print('      %s = %s' % (w, m))
