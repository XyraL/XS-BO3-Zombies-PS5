/* Runs the real main.c against a pretend Black Ops III with every kind of risky memory in it,
 * and a clock that jumps. Every read that lands on risky memory is counted here, apart from the
 * program's own check. Built with -DNO_GATE that check is off, and the tests must fail. */
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
static int fake_sleep(unsigned us);
static int fake_clock(int id, struct timespec *t);
#include "../src/check.h"
#ifdef NO_GATE
#define not_safe(maps, count, game, addr, len) ((void)(maps), (void)(count), (void)(game), (void)(addr), (void)(len), (const char *)NULL)
#endif
#define usleep fake_sleep
#define clock_gettime fake_clock
#define main check_main
#include "../src/main.c"
#undef main
#undef usleep
#undef clock_gettime

#define BASE  0x9a3c000ull
/* What the pretend game has, in order: code, data with the list, and other pieces. */
enum { CODE, DATA, HEAP, SHARED, ROOM, DEVICE, DEVICE2, HIDDEN, GPU, PIECES };
static struct { uint64_t start, size; int prot, type, ok; uint8_t *mem; } P[PIECES] = {
    [CODE]   = { BASE,             0x4000000, 5, 2, 0, 0 },
    [DATA]   = { BASE + 0x4000000, 0x6000000, 3, 1, 1, 0 },
    [HEAP]   = { 0x1250000000,     0x100000,  3, 1, 1, 0 },
    [SHARED] = { 0x1300000000,     0x100000,  0x33, 1, 0, 0 },
    [ROOM]   = { 0x13a0000000,     0x100000,  3, 1, 1, 0 },     /* what the game gives the loader */
    [DEVICE] = { 0x1400000000,     0x100000,  3, 4, 0, 0 },
    [DEVICE2] = { 0x1400100000,    0x100000,  3, 4, 0, 0 },
    [HIDDEN] = { 0x1500000000,     0x100000,  4, 1, 0, 0 },
    [GPU]    = { 0x80000000000,    0x100000,  3, 1, 0, 0 },
};
static struct { const char *version; int runs, starting, busy, mode, names_in, script_in, no_script, bad_row, bad_header, no_rights, revision, changes_place, elsewhere, late, odd, wild, later, other_list, match, closes, restless; } G;
static long T, reads, risky, outside, before; static int rights, bad, calls; static char said[8192];
static uint64_t list_at;

static int fake_clock(int id, struct timespec *t) { (void)id; t->tv_sec = 20000 + T / 1000; t->tv_nsec = T % 1000 * 1000000; return 0; }
static int fake_sleep(unsigned us) { T += us / 1000; return 0; }
static void put_raw(int slot, uint64_t a, uint64_t b, uint64_t c) { uint64_t r[3] = { a, b, c }; memcpy(P[DATA].mem + (list_at + BASE - P[DATA].start) + (int64_t)slot * ROW, r, sizeof(r)); }
static void put(int slot, const char *name, int text_at)
{
    strcpy((char *)P[G.names_in].mem + text_at, name);
    put_raw(slot, P[G.names_in].start + (uint64_t)text_at, 5000, P[G.script_in].start + 0x80000);
}
static uint64_t pick(void) { int k = rand() % (PIECES + 1); return k == PIECES ? (uint64_t)rand() << (rand() % 34) : P[k].start + (uint64_t)rand() % P[k].size; }
#ifdef LOADER
static void setup_script(void);
static void room_back(void);
static void before_read(uint64_t at);
#endif
static void setup(void)
{
    if (!G.names_in) G.names_in = HEAP;
    if (!G.script_in) G.script_in = HEAP;
    P[DEVICE].ok = G.names_in == DEVICE;      /* only the piece with the first name may be read */
    g_game = NULL; g_more_count = 0; memset(g_left, 0, sizeof(g_left));
    list_at = strcmp(G.version, "01.33") == 0 ? T7_LIST_0133 : T7_LIST_0100;
#ifdef LOADER
    room_back();
#endif
    for (int i = 0; i < PIECES; i++) { if (!P[i].mem) P[i].mem = malloc(P[i].size); memset(P[i].mem, 0, P[i].size); }
    uint64_t magic = G.bad_header ? 1 : (T7_MAGIC & 0x00FFFFFFFFFFFFFFull) | (uint64_t)(G.revision ? G.revision : 0x1c) << 56;
    uint32_t crc = 0xCAFE1234, code = 0x100; uint8_t *h = P[G.script_in].mem + 0x80000;
    memcpy(h, &magic, 8); memcpy(h + 8, &crc, 4); memcpy(h + 0x14, &code, 4); memset(h + 0x100, 0xAB, 96);
    { const uint32_t o[10] = { 0x48, 0xf00, 0x100, 0xe00, 0xf00, 0x200, 0x300, 0xf00, 0xf00, 96 }; const uint16_t n[3] = { 1, 4, 5 };    /* tables, and how many rows */
      memcpy(h + 0x0c, o, sizeof(o)); memcpy(h + 0x38, n, sizeof(n)); for (int i = 0x200; i < 0xe00; i++) h[i] = (uint8_t)rand();
      if (G.wild) { const uint32_t far[2] = { 0xfffffff0, 0x7fffffff }; memcpy(h + 0x20, far, 8); } }
    /* other tables on both sides, with the same shape and addresses into everything */
    for (int i = -3000; i < 3000; i++) put_raw(i, pick(), 0x40 + (uint64_t)rand() % 5000, pick());
    for (int i = strcmp(G.version, "01.33") ? 0 : -40; i < 40; i++) put(i, "scripts/shared/filler.gsc", 0x600);
    if (!strcmp(G.version, "01.33")) { put_raw(-5, 0, 0, 0); put_raw(-6, BASE + 0x4000000, 0, 0); }
    put_raw(9, 0, 0, 0);       /* free rows inside the list */
    if (!G.no_script) put(3, T7_SCRIPT, 0x100);
    if (G.mode < 2) put(7, G.mode ? "scripts/mp/_util.gsc" : "scripts/zm/_zm.gsc", 0x500);
    P[DEVICE2].ok = (G.elsewhere > 0 || G.later || G.other_list) && G.names_in == DEVICE && !G.bad_row;
    for (int i = 40; i < 40 + G.elsewhere; i++) put_raw(i, P[DEVICE2].start + 0x7ffc0, 5000, P[DEVICE2].start + 0x80000);
    for (int i = 60; i < 60 + G.later; i++) put_raw(i * 5, P[DEVICE2].start + 0x7ffc0, 5000, P[DEVICE2].start + 0x80000);     /* far behind rows that don't belong */
    for (int i = 20; i < 20 + G.odd; i++) put_raw(i, P[DEVICE2].start + 0x600, 5000, P[DEVICE2].start + 0x80000);
    memcpy(P[DEVICE2].mem + 0x80000, h, 0x400); strcpy((char *)P[DEVICE2].mem + 0x7ffc0, "scripts/zm/_zm_second.gsc");
    /* a second list somewhere else in the data, right across the edge of what is read at once */
    for (int i = 0; i < G.other_list; i++) {
        const uint64_t to = 0x90000 + (uint64_t)i * 0x2000, r[3] = { P[DEVICE2].start + to - 0x40, 5000, P[DEVICE2].start + to };
        memcpy(P[DEVICE2].mem + to, h, 0x1000); snprintf((char *)P[DEVICE2].mem + to - 0x40, 0x40, "scripts/zm/_zm_other%d.gsc", i);
        memcpy(P[DATA].mem + 12 * (0x40000 - 32) - 240 + i * 24, r, sizeof(r));
    }
    /* built-in functions: two tables, one place without neighbours */
    { const uint32_t w[4] = { 0x2e4b8c78, 0x26299103, 0xe48f905e, 0x8ff2374e }; const uint32_t to[4] = { 0x20000, 0x20020, 0x90000, 0x5ffff00 };
      for (int i = 0; i < 4; i++) memcpy(P[DATA].mem + to[i], &w[i], 4); }
    if (G.bad_row) put_raw(0, P[GPU].start + 64, 5000, P[GPU].start);
#ifdef LOADER
    setup_script();
#endif
    char path[256]; mkdir(APPMETA, 0777); mkdir(APPMETA "/" TITLE_ID, 0777); snprintf(path, sizeof(path), "%s/%s/param.sfo", APPMETA, TITLE_ID);
    uint8_t d[64] = { 0, 'P', 'S', 'F' }; d[8] = 36; d[12] = 44; d[16] = 1; d[24] = 6; strcpy((char *)d + 36, "APP_VER"); strcpy((char *)d + 44, G.version);
    int f = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0600); (void)!write(f, d, sizeof(d)); close(f);
}
bool reading_begin(void) { if (G.no_rights) return false; rights++; return true; }
void reading_end(void) { rights = 0; }
bool mem_read(pid_t pid, uint64_t at, void *out, size_t len)
{
#ifdef LOADER
    before_read(at);
#endif
    reads++; if (!rights || pid != 77) { outside++; return false; }
    before += at < list_at + BASE && at + 0x20000 > list_at + BASE;
    memset(out, 0, len);
    for (int i = 0; i < PIECES; i++)
        if (at < P[i].start + P[i].size && at + len > P[i].start) {
            if (!P[i].ok || at < P[i].start || at + len > P[i].start + P[i].size) { risky++; return false; }
            memcpy(out, P[i].mem + (at - P[i].start), len); return true;
        }
    risky++; return false;
}
int sceKernelGetAppInfo(pid_t p, app_info_t *i)
{
    if (rights) outside++;
    if (p == 55) { strcpy(i->title_id, "PPSA00001"); return 0; }
    if (p != 77 || !G.runs || (G.closes && T >= G.closes)) return -1;
    strcpy(i->title_id, TITLE_ID); return 0;
}
int sceKernelSendNotificationRequest(int d, const void *r, size_t s, int b) { (void)d; (void)s; (void)b; if (rights) outside++; strcat(said, (const char *)r + 45); strcat(said, "\n"); return 0; }
/* A match has many more pieces, and while it loads they change all the time. */
static int match_pieces(void)
{
    if (!G.match || T < G.match) return 0;
    return 200 + (G.restless || T < G.match + 60000 ? (int)(T / 1000 * 37 % 1000) : 0);
}
int sysctl(const int *mib, unsigned n, void *out, size_t *size, const void *in, size_t in_size)
{
    (void)n; (void)in; (void)in_size; if (rights) outside++;
    if (mib[2] == KERN_PROC_PROC) {
        size_t need = 3 * 0x100; if (!out) { *size = need; return 0; }
        int pids[3] = { 1, 55, 77 }; memset(out, 0, need);
        for (int i = 0; i < 3; i++) { int len = 0x100; memcpy((char *)out + i * 0x100, &len, 4); memcpy((char *)out + i * 0x100 + 0x48, &pids[i], 4); }
        *size = need; return 0;
    }
    if (G.starting || mib[3] != 77) return -1;
    const int part = offsetof(struct kinfo_vmentry, kve_path) + 8;             /* the console cuts the path short */
    const int extra = 40 + (out ? calls * G.busy + (calls > 1) * G.late : 200) + match_pieces(), all = PIECES + extra;
    if (out) calls++;
    if (out && (size_t)all * (size_t)part > *size) { errno = ENOMEM; return -1; }      /* as the system does */
    int order[PIECES];                      /* the system lists them in order */
    for (int i = 0; i < PIECES; i++) { int k = i; for (; k && P[order[k - 1]].start > P[i].start; k--) order[k] = order[k - 1]; order[k] = i; }
    if (out) for (int n = 0; n < all; n++) {
        const int i = n < PIECES ? order[n] : n;
        struct kinfo_vmentry e; memset(&e, 0, sizeof(e)); e.kve_structsize = part;
        if (i < PIECES) { e.kve_start = P[i].start + (uint64_t)(calls > 1 ? G.changes_place : 0) * 0x4000 * (i == 0); e.kve_end = P[i].start + P[i].size; e.kve_protection = P[i].prot; e.kve_type = P[i].type; }
        else { e.kve_start = 0x90000000000ull + (uint64_t)i * 0x8000; e.kve_end = e.kve_start + 0x4000; e.kve_protection = 3; e.kve_type = 1; }
        memcpy((char *)out + n * part, &e, (size_t)part);
    }
    *size = (size_t)all * (size_t)part; return 0;
}
static char *slurp(void) { static char b[1 << 18]; int f = open(LOG_PATH, O_RDONLY); ssize_t n = f < 0 ? 0 : read(f, b, sizeof(b) - 1); b[n < 0 ? 0 : n] = 0; if (f >= 0) close(f); return b; }
#define OK(c) do { if (!(c)) { bad++; printf("  FAILED line %d: %s\n", __LINE__, #c); } } while (0)
#define SAID(t) OK(strstr(said, t))
#define LOG(t) OK(strstr(slurp(), t))
static void run(void) { T = reads = outside = risky = before = 0; calls = 0; said[0] = 0; rights = 0; g_reads = g_refused = 0;
#ifdef LOADER
    memset(&g_swap, 0, sizeof(g_swap));
#endif
    setup(); check_main();
}
static void go(const char *what)
{
    run();
    OK(risky == 0); OK(before == 0 || !strcmp(G.version, "01.33")); OK(outside == 0); OK(rights == 0); OK(T <= 13000); OK(reads < 60000); OK(access(LOCK_PATH, F_OK) != 0); LOG("=== finished");
    printf("%-26s %5ld reads, %ld risky  %s", what, reads, risky, strchr(said, '\n') + 1);
}
#define NEW(...) unlink(LOG_PATH); G = (typeof(G)){ .version = "01.00", .runs = 1, __VA_ARGS__ }
static void sfo_tests(void)
{
    uint8_t d[200] = { 0, 'P', 'S', 'F' }; char o[16];
    d[8] = 36; d[12] = 44; d[16] = 1; d[20 + 4] = 6; strcpy((char *)d + 36, "APP_VER"); strcpy((char *)d + 44, "01.33");
    OK(sfo_text(d, sizeof(d), "APP_VER", o, sizeof(o)) && !strcmp(o, "01.33")); OK(!sfo_text(d, sizeof(d), "TITLE", o, sizeof(o)));
    srand(7);
    for (int i = 0; i < 300000; i++) {
        uint8_t *c = malloc(120); memcpy(c, d, 120); size_t n = 1 + (size_t)rand() % 120; uint8_t *t = malloc(n); memcpy(t, c, n);
        for (int k = 0; k < 4; k++) t[4 % n + (size_t)rand() % (n - 4 % n)] = (uint8_t)rand();
        sfo_text(t, n, "APP_VER", o, sizeof(o)); free(t); free(c);
    }
    span m[2] = { { 0x400000, 0xC400000, 5, 1 }, { 0x200000000, 0x200100000, 3, 1 } }; uint64_t w = 0, r = room_near(m, 2, 0x5000000, &w);
    OK(w == 0xC400000 && r == 0x5000000 + 0x7FFF0000ull - 0xC400000); OK(room_near(NULL, 0, 0x5000000, &w) > 0);
    span full = { 0, ~0ull, 0, 0 }; OK(room_near(&full, 1, 0x500000000, &w) == 0);
}
static void gate_tests(void)
{
#undef not_safe
    const span m[4] = { { 0x10000, 0x20000, 3, 1 }, { 0x20000, 0x30000, 1, 2 }, { 0x40000, 0x50000, 0x33, 1 }, { 0x7fffffff000, 0x80000010000, 3, 1 } };
    OK(!not_safe(m, 4, NULL, 0x10000, 0x10000)); OK(!not_safe(m, 4, NULL, 0x1fff0, 0x20)); OK(!not_safe(m, 4, NULL, 0x2ffff, 1));
    OK(not_safe(m, 4, NULL, 0x2ffff, 2)); OK(not_safe(m, 4, NULL, 0x30000, 1)); OK(not_safe(m, 4, NULL, 0x40000, 1)); OK(not_safe(m, 4, NULL, 0x3ffff, 2));
    OK(!not_safe(m, 4, NULL, 0x7fffffff000, 0x1000)); OK(not_safe(m, 4, NULL, 0x7ffffffffff, 2)); OK(not_safe(m, 4, NULL, 0x80000000000, 1));
    OK(not_safe(m, 4, NULL, 0, 8)); OK(not_safe(m, 4, NULL, ~0ull - 3, 8)); OK(not_safe(m, 0, NULL, 0x10000, 1)); OK(not_safe(m, 4, NULL, 0x10000, 0));
}
#ifdef LOADER
#include "load.c"
#else
uint64_t fake_authid;
/* Reads the saved list back and compares every part with the pretend game. */
static int parts(const char *kind)
{
    static uint8_t b[40 << 20]; int f = open(LIST_PATH, O_RDONLY), found = 0; if (f < 0) return -1;
    size_t n = 0; ssize_t k; while ((k = read(f, b + n, sizeof(b) - n)) > 0) n += (size_t)k;
    close(f);
    size_t at = 0; uint64_t script = 0;
    while (at + 16 <= n) {
        uint32_t len; uint64_t num; memcpy(&len, b + at + 4, 4); memcpy(&num, b + at + 8, 8);
        const uint8_t *d = b + at + 16; OK(at + 16 + len <= n);
        if (!memcmp(b + at, "HEAD", 4)) script = num;
        uint64_t from = !memcmp(b + at, "TABL", 4) ? BASE + num : !memcmp(b + at, "NAME", 4) ? 0 : !memcmp(b + at, "HEAD", 4) ? num : script + num;
        for (int i = 0; from && i < PIECES; i++) if (from >= P[i].start && from < P[i].start + P[i].size) { OK(P[i].ok); OK(!memcmp(d, P[i].mem + (from - P[i].start), len)); }
        found += !memcmp(b + at, kind, 4); at += 16 + len;
    }
    OK(at == n); return found;
}
int main(void)
{
    mkdir(DIR_PATH, 0777); setvbuf(stdout, NULL, _IONBF, 0); sfo_tests(); gate_tests(); srand(11);
    NEW(.names_in = DEVICE, .script_in = DEVICE, .mode = 0); go("like the real console"); SAID("Done, 39 scripts listed"); LOG("this piece is allowed now: 0x1400000000-0x1400100000"); LOG("list: 39 scripts"); LOG("4 places"); puts(slurp());
    OK(parts("NAME") == 39); OK(parts("HEAD") == 39); OK(parts("EXPO") == 39); OK(parts("IMPO") == 39); OK(parts("TABL") == 4);
    G.later = 40; go("Zombies scripts far behind"); SAID("79 scripts listed, 41 of them for Zombies"); LOG(" doesn't belong: 0x"); LOG("0 places look like script rows"); OK(parts("NAME") == 79); G.later = 0;
    G.other_list = 20; G.mode = 2; go("Zombies in another list"); SAID("59 scripts listed, 20 of them for Zombies"); LOG("20 places look like script rows, 20 are"); LOG("_zm_other7.gsc"); OK(parts("NAME") == 59); OK(parts("TABL") == 4); G.other_list = 0; G.mode = 0;
    G.elsewhere = 10; go("scripts in two pieces"); SAID("49 scripts listed"); LOG("this piece is allowed too: 0x1400100000-0x1400200000"); OK(parts("NAME") == 49);
    unlink(LOG_PATH); G.elsewhere = 0; G.odd = 10; go("odd rows elsewhere"); SAID("29 scripts listed"); LOG("in piece 0x1400100000"); OK(!strstr(slurp(), "allowed too"));
    G.odd = 0; G.mode = 2; go("at the main menu"); SAID("39 scripts listed, but none for Zombies"); OK(parts("NAME") == 39);
    G.mode = 1; go("Multiplayer"); SAID("39 scripts listed, but none for Zombies");
    G.mode = 0; G.wild = 1; go("wild numbers in a header"); SAID("39 scripts listed"); OK(parts("NAME") == 39); OK(parts("EXPO") == 0);
    NEW(.version = "01.33", .mode = 0); go("01.33"); SAID("77 scripts listed");
    NEW(.names_in = SHARED); go("names in shared memory"); SAID("I stopped"); LOG("shared with the graphics chip"); LOG("its name: 0x1300000600");
    NEW(.names_in = GPU); go("names in graphics memory"); SAID("I stopped"); LOG("graphics memory");
    NEW(.script_in = SHARED); go("script in shared memory"); SAID("isn't readable the safe way"); LOG("its script: 0x1300080000"); LOG("permission 0x33");
    NEW(.script_in = DEVICE); go("script in a device"); SAID("isn't readable the safe way"); LOG("its script: 0x1400080000");
    NEW(.bad_row = 1); go("other data at the list"); SAID("I stopped");
    NEW(.busy = 100); go("match is loading"); SAID("busy or loading"); OK(reads == 0);
    NEW(.changes_place = 1); go("game restarts meanwhile"); OK(risky == 0);
    NEW(.starting = 1); go("no memory map"); SAID("busy or loading"); OK(reads == 0);
    NEW(.no_rights = 1); go("no rights"); SAID("didn't get the right"); OK(reads == 0);
    NEW(.runs = 0); go("game not running"); SAID("isn't running"); OK(reads == 0);
    NEW(.version = "01.26"); go("unknown version"); SAID("I only know"); OK(reads == 0);
    long all = 0, wrong = 0;
    for (int i = 0; i < 25; i++) { srand((unsigned)i); NEW(.mode = i % 3, .bad_row = i % 7 == 0, .names_in = i % 2 ? DEVICE : HEAP, .script_in = i % 2 ? DEVICE : HEAP, .elsewhere = i % 5, .odd = i % 3, .later = i % 4 * 10, .other_list = i % 5 * 5); run(); all += reads; wrong += risky + outside + before; }
    printf("25 random neighbourhoods: %ld reads, %ld risky\n", all, wrong); OK(wrong == 0);
    printf(bad ? "%d FAILED\n" : "all good\n", bad); return bad != 0;
}
#endif
