#!/usr/bin/env python3
"""Makes a test script for Black Ops III 01.00 that is as big as a real menu. It shows a text every
10 seconds. Everything it uses lies behind a long stretch of unused functions, so it only works
when the whole script is in place. Usage: make_test_script.py <output> [size]
SPDX-License-Identifier: GPL-3.0-or-later"""
import struct
import sys

NAME = b"scripts/shared/duplicaterender_mgr.gsc\0"
INCLUDES = [b"scripts/shared/" + n + b"_shared\0" for n in (b"util", b"system", b"math", b"clientfield", b"callbacks")]
TEXT = b"XyraLScripts BO3: big script works\0"


def t7_hash(s):
    x = 0x4B9ACE2F
    for c in s.lower().encode():
        x = ((x ^ c) * 0x1000193) & 0xFFFFFFFF
    return (x * 0x1000193) & 0xFFFFFFFF


def build(size):
    out = bytearray(0x48)
    def add(data, align=1):
        out.extend(b"\0" * (-len(out) % align))
        at = len(out)
        out.extend(data)
        return at
    includes = [add(i) for i in INCLUDES]
    name = add(NAME)
    include_table = add(struct.pack("<5I", *includes))
    cseg = len(out)
    init = add(b"\x0d\0\x10\0", 8)                      # CheckClearParams, End
    tail = 0x400                                        # room for everything below
    while len(out) + 8 <= size - tail:
        add(b"\x0d\0\x10\0\0\0\0\0", 8)
    text = add(TEXT)
    main = add(b"", 8)
    out += struct.pack("<HHBBHH", 0x000D, 0x3BBA, 10, 0, 0x0404, 0x000E)    # wait 10; call ...
    out += b"\xbf\x3c"                                  # GetString
    text_at = add(struct.pack("<I", text), 4)
    call = add(struct.pack("<HBx", 0x0650, 0), 2)       # ... iprintlnbold
    add(struct.pack("<Q", t7_hash("iprintlnbold")), 8)
    out += struct.pack("<HH", 0x1352, 0x0085)           # DecTop, Jump
    out += struct.pack("<hH", main + 2 - (len(out) + 2), 0x0010)
    cseg_size = len(out) - cseg
    own = t7_hash("duplicate_render")
    exports = add(struct.pack("<IIIIBBH", 1, main, t7_hash("__init__sytem__"), own, 0, 2, 0) +
                  struct.pack("<IIIIBBH", 2, init, t7_hash("__init__"), own, 0, 0, 0), 4)
    imports = add(struct.pack("<IIHBBI", t7_hash("iprintlnbold"), own, 1, 1, 0x22, call), 4)
    strings = add(struct.pack("<IBBHI", text, 1, 0, 0, text_at), 4)
    end = len(out)
    out.extend(b"\0" * (size - end))
    struct.pack_into("<8s12I6H4B", out, 0, b"\x80GSC\r\n\0\x1b", 0, include_table, strings, cseg, strings, end, exports, imports,
                     end, end, cseg_size, name, 1, 2, 1, 0, 0, 0, 5, 0, 0, 0)
    assert len(out) == size and end <= size
    return bytes(out)


if __name__ == "__main__":
    data = build(int(sys.argv[2]) if len(sys.argv) > 2 else 696320)
    open(sys.argv[1], "wb").write(data)
