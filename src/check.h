/* Looks at the script list of a running Black Ops III and says what it finds. Only reads.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Where the script list is, counted from where the game is loaded. 01.33: from public projects,
   Loadstone by Tazhys (GPL-3.0) and PS4-BO3-GSC-Injector (absolute 0x547EEF0, which is 0x400000
   more). 01.00: seen on a real console with checks v0.4 and v0.6, its first row. */
#define T7_LIST_0133 0x507EEF0ull
#define T7_LIST_0100 0x83A8118ull
#define T7_MAGIC     0x1C000A0D43534780ull   /* the highest byte is the script version */
#define T7_ANY_MAGIC(m) (((m) & 0x00FFFFFFFFFFFFFFull) == (T7_MAGIC & 0x00FFFFFFFFFFFFFFull))
#define T7_SCRIPT    "scripts/shared/duplicaterender_mgr.gsc"
#define ROW          0x18           /* name, size, script */
#define ROWS_MAX     4096
#define FREE_MAX     8              /* this many free rows in a row still belong to the list */

typedef bool (*read_fn)(void *ctx, uint64_t addr, void *out, size_t len);
typedef void (*say_fn)(const char *text);
typedef bool (*may_fn)(uint64_t name, uint64_t script, size_t len);   /* may this row's name be read? */
typedef void (*row_fn)(const char *name, uint64_t script, size_t len);

/* The name stands right in front of its script. */
bool script_shape(uint64_t name, uint64_t script);

/* A piece of the game's memory, as the system lists it. */
typedef struct { uint64_t start, end; int prot, type; } span;

/* The gate in front of every read. NULL when a range is ordinary memory that the processor may
   read, else why not. Graphics memory, devices, code and unlisted places are never read.
   `game` is the one exception, or NULL: the piece that holds the game's own scripts. The PS5
   lists it as type 4, like a device, but names in it were read fine by v0.4 and v0.6. */
const char *not_safe(const span *maps, int count, const span *game, uint64_t addr, size_t len);
/* The piece an address is in, if it may be that exception. */
const span *script_piece(const span *maps, int count, uint64_t addr);

typedef struct {
    int      mode;                  /* guessed from the scripts, 15 when unclear */
    uint64_t entry;                 /* row of our script, 0 when not in the list */
    uint64_t buffer, magic;
    int32_t  len;
    uint32_t crc;
    bool     good;
    int      scripts, zm, mp, cp, unread;    /* unread: rows whose name is in memory we leave alone */
    char     first[96];
} t7_state;

/* Reads the list from a known row and stops at the first row that doesn't belong. Looks before
   that row too, unless it is the first one: other tables come before that.
   With `go_on` it skips rows that don't belong instead of stopping. From then on a name is only
   read when the row has the shape every script of the game has: the name right in front of it. */
bool t7_look(read_fn rd, void *ctx, uint64_t at, bool is_first, bool go_on, may_fn may, row_fn each, say_fn say, t7_state *s);
bool t7_head(read_fn rd, void *ctx, t7_state *s);

bool is_script_name(const char *n);
bool read_text(read_fn rd, void *ctx, uint64_t addr, char *out, size_t size);
bool sfo_text(const uint8_t *data, size_t size, const char *key, char *out, size_t out_size);
const char *t7_mode(int mode);
/* The largest free room that is completely within 2 GB of an address. Maps are in order. */
uint64_t room_near(const span *maps, int count, uint64_t near, uint64_t *where);
