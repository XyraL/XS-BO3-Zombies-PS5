/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "check.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define PROT_CPU_READ 0x01
#define PROT_CODE     0x04
#define PROT_GPU      0x30
#define GPU_FROM      0x80000000000ull      /* graphics memory on the PS5 starts here */

const span *script_piece(const span *maps, int count, uint64_t addr)
{
    for (int i = 0; i < count; i++)
        if (addr >= maps[i].start && addr < maps[i].end) return maps[i].prot == 3 && maps[i].type == 4 && maps[i].end <= GPU_FROM ? &maps[i] : NULL;
    return NULL;
}

const char *not_safe(const span *maps, int count, const span *game, uint64_t addr, size_t len)
{
    if (len == 0 || addr < 0x10000 || addr + len < addr) return "not an address";
    if (addr + len > GPU_FROM) return "graphics memory";
    if (game && addr >= game->start && addr + len <= game->end) return NULL;
    int lo = 0, hi = count;
    while (lo < hi) {                       /* the first piece that ends after addr */
        const int mid = lo + (hi - lo) / 2;
        if (maps[mid].end <= addr) lo = mid + 1; else hi = mid;
    }
    for (uint64_t at = addr; at < addr + len; lo++) {
        if (lo >= count || maps[lo].start > at) return "not in the memory map";
        if (maps[lo].prot & PROT_GPU) return "shared with the graphics chip";
        if (maps[lo].prot & PROT_CODE) return "code";
        if (!(maps[lo].prot & PROT_CPU_READ)) return "not readable";
        if (maps[lo].type < 1 || maps[lo].type > 3) return "not ordinary memory";   /* 1 default, 2 file, 3 swap */
        at = maps[lo].end;
    }
    return NULL;
}

/* Reads a text that ends within `size`. */
bool read_text(read_fn rd, void *ctx, uint64_t addr, char *out, size_t size)
{
    size_t got = 0;
    out[0] = '\0';
    while (got + 1 < size) {
        size_t n = 64 - (addr + got) % 64;      /* small steps, so the end of a piece is no problem */
        if (n > size - 1 - got) n = size - 1 - got;
        if (!rd(ctx, addr + got, out + got, n)) break;
        for (size_t i = 0; i < n; i++, got++) {
            if (out[got] == '\0') return got > 0;
            if (out[got] < 0x20 || out[got] > 0x7e) goto bad;
        }
    }
bad:
    out[0] = '\0';
    return false;
}

static bool same_script(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if ((*a == '\\' ? '/' : *a | (*a >= 'A' && *a <= 'Z' ? 0x20 : 0)) != *b) return false;
    return *a == *b;
}

bool is_script_name(const char *n)
{
    size_t l = strlen(n);
    return l > 12 && strncasecmp(n, "scripts", 7) == 0 && (n[7] == '/' || n[7] == '\\') &&
           (strcasecmp(n + l - 4, ".gsc") == 0 || strcasecmp(n + l - 4, ".csc") == 0);
}

bool script_shape(uint64_t name, uint64_t script)
{
    return script > name && script - name <= 256 && script % 8 == 0;
}

typedef struct { uint64_t name, len, buffer; } row;

/* 1: a script, 2: looks like one but its name is in memory we leave alone, 0: a free row,
   -1: doesn't belong to the list. */
static int row_kind(read_fn rd, void *ctx, may_fn may, const row *r, char *name, size_t size)
{
    if (r->len == 0 && r->buffer == 0) return 0;
    if ((r->len >> 32) || r->len < 0x40 || r->len > 32 * 1024 * 1024 || !r->name || !r->buffer) return -1;
    if (!may(r->name, r->buffer, (size_t)r->len)) return 2;
    return read_text(rd, ctx, r->name, name, size) && is_script_name(name) ? 1 : -1;
}

static void add(t7_state *s, uint64_t at, const row *r, const char *name)
{
    char m = (name[8] | 0x20), p = (name[9] | 0x20);
    const bool dir = name[8] && name[9] && (name[10] == '/' || name[10] == '\\') && p == (m == 'z' ? 'm' : 'p');
    if (s->scripts++ == 0) snprintf(s->first, sizeof(s->first), "%s", name);
    s->zm += dir && m == 'z'; s->mp += dir && m == 'm'; s->cp += dir && m == 'c';
    if (!s->entry && same_script(name, T7_SCRIPT)) { s->entry = at; s->buffer = r->buffer; s->len = (int32_t)r->len; }
}

bool t7_look(read_fn rd, void *ctx, uint64_t at, bool is_first, bool go_on, may_fn may, row_fn each, say_fn say, t7_state *s)
{
    char name[96], text[160];
    row r;
    memset(s, 0, sizeof(*s));
    s->mode = 15;
    if (!rd(ctx, at, &r, sizeof(r))) { say("the first row can't be read"); return false; }
    snprintf(text, sizeof(text), "first row: name at 0x%llx, size %llu, script at 0x%llx", (unsigned long long)r.name, (unsigned long long)r.len, (unsigned long long)r.buffer);
    say(text);
    if (row_kind(rd, ctx, may, &r, name, sizeof(name)) != 1) { say("the first row isn't a script"); return false; }
    add(s, at, &r, name);
    if (each) each(name, r.buffer, (size_t)r.len);
    for (int dir = 1; dir >= (is_first ? 1 : -1); dir -= 2) {
        int empty = 0, i = 1, skipped = 0;
        const char *why = "the limit";
        for (; i < ROWS_MAX; i++) {
            const uint64_t here = at + (uint64_t)((int64_t)i * dir * ROW);
            if (i % 128 == 1) {     /* on the disk before it is done */
                snprintf(text, sizeof(text), "reading rows %s from 0x%llx", dir > 0 ? "after" : "before", (unsigned long long)here);
                say(text);
            }
            if (!rd(ctx, here, &r, sizeof(r))) { why = "a row that can't be read"; break; }
            const int kind = skipped && r.buffer && !script_shape(r.name, r.buffer) ? -1 : row_kind(rd, ctx, may, &r, name, sizeof(name));
            if (kind < 0) {
                if (!go_on) { why = "a row that doesn't belong"; break; }
                if (++skipped <= 8) {
                    snprintf(text, sizeof(text), "row %d doesn't belong: 0x%llx, 0x%llx, 0x%llx", i, (unsigned long long)r.name, (unsigned long long)r.len, (unsigned long long)r.buffer);
                    say(text);
                }
                continue;
            }
            if (kind == 0) { if (++empty > FREE_MAX && !go_on) { why = "free rows"; break; } continue; }
            empty = 0;
            if (kind == 2) { s->unread++; continue; }
            add(s, here, &r, name);
            if (each) each(name, r.buffer, (size_t)r.len);
        }
        snprintf(text, sizeof(text), "%d rows %s, stopped at %s, %d skipped", i - 1, dir > 0 ? "after" : "before", why, skipped);
        say(text);
    }
    s->mode = s->zm > s->mp && s->zm > s->cp ? 0 : s->mp > s->zm && s->mp > s->cp ? 1 : s->cp > s->zm && s->cp > s->mp ? 2 : 15;
    return true;
}

/* The start of our script. False when it can't be read. */
bool t7_head(read_fn rd, void *ctx, t7_state *s)
{
    uint8_t head[12];
    s->good = false;
    if (!s->entry || !rd(ctx, s->buffer, head, sizeof(head))) return false;
    memcpy(&s->magic, head, 8);
    memcpy(&s->crc, head + 8, 4);
    s->good = T7_ANY_MAGIC(s->magic);
    return true;
}

const char *t7_mode(int mode)
{
    return mode == 0 ? "Zombies" : mode == 1 ? "Multiplayer" : mode == 2 ? "Campaign" : mode < 0 ? "can't be read" : "not chosen";
}

static uint32_t le32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* One text value out of a param.sfo. */
bool sfo_text(const uint8_t *d, size_t size, const char *key, char *out, size_t out_size)
{
    if (size < 20 || le32(d) != 0x46535000) return false;
    const uint64_t keys = le32(d + 8), values = le32(d + 12), n = le32(d + 16);
    for (uint64_t i = 0; i < n && 20 + (i + 1) * 16 <= size; i++) {
        const uint8_t *e = d + 20 + i * 16;
        const uint64_t k = keys + (e[0] | (uint64_t)e[1] << 8), v = values + le32(e + 12), len = le32(e + 4);
        if (k >= size || !memchr(d + k, 0, size - k) || strcmp((const char *)d + k, key) != 0) continue;
        if (v > size || len > size - v || len == 0 || out_size == 0) return false;
        size_t c = len < out_size ? len : out_size;
        for (size_t j = 0; j < c; j++) out[j] = d[v + j] == 0 ? 0 : d[v + j] < 0x20 || d[v + j] > 0x7e ? '?' : (char)d[v + j];
        out[c - 1] = '\0';
        return true;
    }
    return false;
}

uint64_t room_near(const span *maps, int count, uint64_t near, uint64_t *where)
{
    const uint64_t reach = 0x7FFF0000ull, low = near > reach + 0x10000 ? near - reach : 0x10000, high = near + reach;
    uint64_t best = 0, from = low;
    for (int i = 0; i <= count; i++) {
        uint64_t to = i < count ? maps[i].start : high;
        if (to > high) to = high;
        if (to > from && to - from > best) { best = to - from; *where = from; }
        if (i < count && maps[i].end > from) from = maps[i].end;
        if (from >= high) break;
    }
    return best;
}
