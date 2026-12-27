#!/usr/bin/env python3
"""Joins the menu's files into one source for the compiler, and puts the #define values in.
build_menu.py <menu folder> <out.gsc> ; prints where each file starts, so an error's line can be found."""
import glob, os, re, sys
root, out = sys.argv[1:3]
files = [os.path.join(root, 'main.gsc')] + sorted(f for f in glob.glob(os.path.join(root, '**', '*.gsc'), recursive=True) if os.path.basename(f) != 'main.gsc')
defs, text, where, line = {}, [], [], 1
def define(m): defs[m[1]] = m[2].strip(); return ''
for f in files:
    s = open(f, encoding='utf-8').read().lstrip('\ufeff').replace('\r\n', '\n')
    s = re.sub(r'^#define\s+(\w+)\s*=?\s*([^;\n]+);?[ \t]*$', define, s, flags=re.M).rstrip('\n') + '\n'
    where.append((line, os.path.relpath(f, root).replace('\\', '/'))); line += s.count('\n'); text.append(s)
s = ''.join(text)
if defs: s = re.sub(r'\b(' + '|'.join(defs) + r')\b', lambda m: defs[m[1]], s)
open(out, 'w', encoding='utf-8', newline='\n').write(s)
open(out + '.lines', 'w').write('\n'.join('%d %s' % w for w in where))
