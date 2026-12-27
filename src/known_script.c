/* In version 01.00 duplicaterender_mgr.gsc only registers itself and has an empty __init__, so
 * nothing is lost when ours takes its place.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "known_script.h"
#include <string.h>

enum { TEXT = 0xdd, NAME = 0xee, CODE = 0x138, CODE_END = 0x16c, INIT = 0x178, EXPORTS = 0x17c, IMPORTS = 0x1a4, STRINGS = 0x1c4 };
#define NAMESPACE 0x1c38f9cfu           /* duplicate_render */
static const char GAME_TEXT[] = "duplicate_render";

/* From the logs of check v0.8 and loader v0.1. */
static const uint8_t HEADER[0x48] = {
    0x80,0x47,0x53,0x43,0x0d,0x0a,0x00,0x1b, 0xe7,0x17,0x35,0xa8, 0x15,0x01,0,0, 0xc4,0x01,0,0, 0x29,0x01,0,0, 0xc4,0x01,0,0, 0xd0,0x01,0,0,
    0x7c,0x01,0,0, 0xa4,0x01,0,0, 0xd0,0x01,0,0, 0xd0,0x01,0,0, 0x53,0,0,0, 0xee,0,0,0, 1,0,2,0,2,0,0,0, 0,0,0,0,5,0,0,0 };
static const uint8_t GAME_CODE[CODE_END - CODE] = {
    0x0d,0x00,0x0e,0x00,0x29,0x3b,0xb1,0x01,0x0a,0x2e,0x67,0x53,0x45,0x71,0x56,0x70,0xeb,0xd8,0x87,0x8c,0,0,0,0,
    0x61,0x34,0x4f,0x4e,0xdd,0,0,0,0x50,0x06,0x00,0x2f,0x34,0x75,0x31,0x73,0x66,0x61,0xf1,0x50,0,0,0,0,0x52,0x13,0x10,0x00 };

static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }

const char *not_known(const uint8_t *o, size_t size)
{
    static const uint8_t init[4] = { 0x0d, 0, 0x10, 0 };
    if (size != SCRIPT_SIZE) return "size";
    if (memcmp(o, HEADER, sizeof(HEADER))) return "header";
    if (memcmp(o + TEXT, GAME_TEXT, sizeof(GAME_TEXT))) return "text";
    if (memcmp(o + NAME, "scripts/shared/duplicaterender_mgr.gsc", 39)) return "name";
    if (memcmp(o + CODE, GAME_CODE, sizeof(GAME_CODE)) || memcmp(o + INIT, init, sizeof(init))) return "code";
    const uint8_t *e = o + EXPORTS, *i = o + IMPORTS, *s = o + STRINGS;
    /* two functions: address, namespace, no parameters, and only the first starts by itself */
    if (u32(e + 4) != CODE || u32(e + 24) != INIT || u32(e + 12) != NAMESPACE || u32(e + 32) != NAMESPACE) return "functions";
    if (e[16] || e[36] || e[17] != 2 || (e[37] & 3)) return "kind of functions";
    /* two calls with one place each: system::register and &__init__ */
    const uint32_t a = u32(i + 12), b = u32(i + 28);
    if (u16(i + 8) != 1 || u16(i + 24) != 1 || !((a == 0x158 && b == 0x140) || (a == 0x140 && b == 0x158))) return "calls";
    if (u32(s) != TEXT || s[4] != 1 || u32(s + 8) != 0x154) return "table of texts";
    return NULL;
}
