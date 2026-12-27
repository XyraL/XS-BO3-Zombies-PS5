/* XyraLScripts BO3 check for PS5. Takes one short look at a running Black Ops III and writes down
 * which functions its scripts have and use, and the game's own tables of built-in ones. Then it ends. It does not write into the game, stop it or attach to it, and it
 * does not walk the system's own lists of the game: those change while a match loads, and
 * following them without a lock can crash the console. The memory map comes from sysctl, which
 * locks it, and nothing is read that this map doesn't show as ordinary memory.
 *
 * Built with -DLOADER it is the loader: at the main menu it also replaces one small script of the
 * game by the script that is built into it, see put_script. For that it pauses the game for a
 * moment, as its debugger, and gets memory from it. It then waits until the match has loaded our
 * script and makes the list lead to the game's own again, because only Zombies can load ours.
 * Closing the game undoes everything.
 *
 * Helpers for finding the game come from our BO2 loader, which is based on DeadOps
 * (MIT) and TheRealRetro's PS5 port (GPL-3.0-or-later).
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>
#include <time.h>
#include <unistd.h>

#include <ps5/kernel.h>

#include "check.h"
#include "read.h"
#ifdef LOADER
#include "known_script.h"
#include "write.h"
#endif

#ifdef LOADER
#define NAME       "BO3 loader"
#define FILES      "bo3-loader-v9"
#define VERSION    "0.9"
#else
#define NAME       "BO3 check"
#define FILES      "bo3-check-v10"
#define VERSION    "1.0"
#define LIST_PATH  DIR_PATH "/bo3-functions.bin"
#endif
#ifndef DIR_PATH
#define DIR_PATH   "/data/xyralscripts"
#endif
#ifndef APPMETA
#define APPMETA    "/user/appmeta"
#endif
#define LOG_PATH   DIR_PATH "/" FILES ".log"
#define LOCK_PATH  DIR_PATH "/" FILES ".lock"
#define TITLE_ID   "CUSA02290"
#ifdef LOADER
#define NOW "Start a solo Zombies match."
#define KNOWN "I only work with version 01.00 of Black Ops 3, so I changed nothing."
#else
#define KNOWN "I only know versions 01.00 and 01.33 of Black Ops 3, so I didn't look."
#endif
#define QUIET      32                  /* pieces of memory that may come and go in 3 s */
#define MAX_MAPS   65536

typedef struct { uint32_t app_id; uint64_t unknown1; char title_id[16]; char unknown2[0x40]; } app_info_t;
int sceKernelGetAppInfo(pid_t pid, app_info_t *info);
int sceKernelSendNotificationRequest(int device, const void *req, size_t size, int blocking);

/* Sending the check again starts it afresh: the newest one writes its number here, and an
   older one that sees another number stops. */
static void take_over(void)
{
    char buf[16];
    int n = snprintf(buf, sizeof(buf), "%d\n", getpid()), fd = open(LOCK_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) { (void)!write(fd, buf, (size_t)n); close(fd); }
}

static bool still_mine(void)
{
    char buf[16] = { 0 };
    int fd = open(LOCK_PATH, O_RDONLY);
    if (fd < 0) return true;
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    return n <= 0 || atoi(buf) == getpid();
}
static long g_start;
static long now_ms(void);

static void logmsg(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void logmsg(const char *fmt, ...)
{
    if (!still_mine()) return;
    char line[512];
    va_list ap;
    int at = snprintf(line, sizeof(line), "[%4ld s] ", g_start ? (now_ms() - g_start) / 1000 : 0L);
    va_start(ap, fmt);
    int n = vsnprintf(line + at, sizeof(line) - 1 - (size_t)at, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    n += at;
    if (n > (int)sizeof(line) - 2) n = sizeof(line) - 2;
    line[n++] = '\n';
    int fd = open(LOG_PATH, O_WRONLY | O_CREAT | O_APPEND, 0666);
    /* On the disk at once, so the last line is still there if the console crashes. */
    if (fd >= 0) { (void)!write(fd, line, (size_t)n); if (line[at] != 's' || line[at + 1] != ' ') fsync(fd); close(fd); }
}

static void notify(const char *text)
{
    struct { char unused[45]; char message[3075]; } req;
    if (!still_mine()) return;
    memset(&req, 0, sizeof(req));
    snprintf(req.message, sizeof(req.message), "XyraLScripts " NAME " " VERSION "\n%s", text);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
    logmsg("message: %s", text);
}

static long now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000L + t.tv_nsec / 1000000L;
}

/* Rights for this payload itself, so it can see the folders and read the game. */
static void own_rights(void)
{
    pid_t self = getpid();
    intptr_t root = kernel_get_root_vnode();
    if (root) { kernel_set_proc_rootdir(self, root); kernel_set_proc_jaildir(self, root); }
    kernel_set_ucred_uid(self, 0);
    kernel_set_ucred_ruid(self, 0);
    kernel_set_ucred_svuid(self, 0);
    kernel_set_ucred_rgid(self, 0);
    kernel_set_ucred_svgid(self, 0);
}

static int list_pids(pid_t *out, int max)
{
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 }, count = 0;
    size_t size = 0;
    if (sysctl(mib, 4, NULL, &size, NULL, 0) != 0) return 0;
    size += size / 4;
    uint8_t *buf = malloc(size);
    if (!buf || sysctl(mib, 4, buf, &size, NULL, 0) != 0) { free(buf); return 0; }
    for (uint8_t *p = buf; p + 0x4C <= buf + size && count < max;) {
        int len = *(int *)p;                    /* ki_structsize */
        if (len < 0x4C || p + len > buf + size) break;
        pid_t pid = *(pid_t *)(p + 0x48);       /* ki_pid */
        if (pid > 1) out[count++] = pid;
        p += len;
    }
    free(buf);
    return count;
}

static bool title_of(pid_t pid, char out[17])
{
    app_info_t info;
    memset(&info, 0, sizeof(info));
    if (sceKernelGetAppInfo(pid, &info) != 0) return false;
    memcpy(out, info.title_id, 16);
    out[16] = '\0';
    return strncmp(out, "CUSA", 4) == 0 || strncmp(out, "PPSA", 4) == 0;
}

/* The game's memory map, in order. 0 when the console does not give it, -1 when it is
   not in order. */
static int read_maps(pid_t pid, span *maps, uint64_t *first_code)
{
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, pid }, count = 0;
    size_t size = 0;
    *first_code = 0;
    if (sysctl(mib, 4, NULL, &size, NULL, 0) != 0 || size == 0 || size > 64 * 1024 * 1024) return 0;
    size += size / 3;
    uint8_t *buf = malloc(size);
    if (!buf || sysctl(mib, 4, buf, &size, NULL, 0) != 0) { free(buf); return 0; }
    const size_t least = offsetof(struct kinfo_vmentry, kve_protection) + sizeof(int);
    for (uint8_t *p = buf; p + least <= buf + size && count < MAX_MAPS;) {
        struct kinfo_vmentry e;
        int len;
        memcpy(&len, p, sizeof(len));
        if (len < (int)least || p + len > buf + size) break;
        memset(&e, 0, sizeof(e));
        memcpy(&e, p, (size_t)len < sizeof(e) ? (size_t)len : sizeof(e));
        if (e.kve_end <= e.kve_start || (count && e.kve_start < maps[count - 1].end)) { count = -1; break; }
        if (!*first_code && (e.kve_protection & 4)) *first_code = e.kve_start;
        maps[count++] = (span){ e.kve_start, e.kve_end, e.kve_protection, e.kve_type };
        p += len;
    }
    free(buf);
    return count;
}

static bool log_version(const char *title, char *version, size_t size)
{
    static const char *const places[] = { APPMETA "/%s/param.sfo", "/system_data/priv/appmeta/%s/param.sfo", "/user/patch/%s/param.sfo" };
    for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
        char path[128], app[16] = "?";
        static uint8_t data[64 * 1024];
        snprintf(path, sizeof(path), places[i], title);
        int fd = open(path, O_RDONLY);
        if (fd < 0) continue;
        ssize_t n = read(fd, data, sizeof(data));
        close(fd);
        if (n <= 0 || !sfo_text(data, (size_t)n, "APP_VER", app, sizeof(app))) continue;
        logmsg("installed: %s version %s", title, app);
        snprintf(version, size, "%s", app);
        return true;
    }
    logmsg("installed: no version found for %s", title);
    return false;
}

static span g_maps[MAX_MAPS];
static int g_map_count, g_reads, g_refused;
static const span *g_game;           /* the piece with the first script, once it is known */
static const span *g_more[64];       /* more pieces like it, see may_read */
static int g_more_count;
static struct { int piece, rows; } g_left[12];   /* pieces with names that were left alone */

static const char *closed(uint64_t addr, size_t len)
{
    const char *why = not_safe(g_maps, g_map_count, g_game, addr, len);
    for (int i = 0; why && i < g_more_count; i++) if (!not_safe(g_maps, g_map_count, g_more[i], addr, len)) return NULL;
    return why;
}

/* The only way this program reads from the game. Everything is read twice into differently
   filled memory and counts only when both agree, because a blocked read can report success and
   copy nothing. */
static bool game_read(void *ctx, uint64_t addr, void *out, size_t len)
{
    const pid_t pid = *(const pid_t *)ctx;
    uint8_t again[128];
    if (len > sizeof(again)) return false;
    const char *why = closed(addr, len);
    if (why) {
        if (g_refused++ < 10) logmsg("not read: 0x%llx, %s", (unsigned long long)addr, why);
        return false;
    }
    memset(out, 0xA5, len);
    memset(again, 0x5A, len);
    g_reads += 2;
    return mem_read(pid, addr, out, len) && mem_read(pid, addr, again, len) && memcmp(out, again, len) == 0;
}

/* Asked before a name in the list is read. In a match scripts can be in more pieces than the first
   one. Such a piece is only opened when it is of the same kind and near the first, and the row has
   the shape every script of the game has: the name right in front of the script. */
static bool may_read(uint64_t addr, uint64_t script, size_t len)
{
    if (!closed(addr, 1)) return true;
#ifndef LOADER
    const span *p = script_piece(g_maps, g_map_count, addr);
    if (p && g_game && p->start >= g_game->start && p->end <= g_game->start + 0x800000000ull && g_more_count < 64 && script_shape(addr, script) && script + len <= p->end) {
        g_more[g_more_count++] = p;
        logmsg("this piece is allowed too: 0x%llx-0x%llx", (unsigned long long)p->start, (unsigned long long)p->end);
        return true;
    }
#else
    (void)script; (void)len;
#endif
    int piece = -1;
    for (int i = 0; i < g_map_count && piece < 0; i++) if (addr >= g_maps[i].start && addr < g_maps[i].end) piece = i;
    for (int i = 0; i < 12; i++) {
        if (g_left[i].rows && g_left[i].piece != piece) continue;
        g_left[i].piece = piece; g_left[i].rows++;
        break;
    }
    return false;
}

static void say(const char *text) { logmsg("%s", text); }

static void log_place(const char *what, uint64_t at)
{
    for (int i = 0; i < g_map_count; i++)
        if (at >= g_maps[i].start && at < g_maps[i].end) {
            logmsg("%s: 0x%llx, in 0x%llx-0x%llx, permission 0x%x, type %d", what, (unsigned long long)at, (unsigned long long)g_maps[i].start, (unsigned long long)g_maps[i].end, g_maps[i].prot, g_maps[i].type);
            return;
        }
    logmsg("%s: 0x%llx, not in the memory map", what, (unsigned long long)at);
}

static pid_t find_game(void)
{
    pid_t pids[1024];
    const int n = list_pids(pids, 1024);
    for (int i = 0; i < n; i++) {
        char title[17];
        if (title_of(pids[i], title) && strcmp(title, TITLE_ID) == 0) return pids[i];
    }
    return 0;
}

/* The first script of the list tells which piece of memory holds the scripts. */
static const char *first_script(pid_t pid, uint64_t list)
{
    uint64_t r[3];
    char name[96];
    if (!game_read(&pid, list, r, sizeof(r))) return "I stopped, because the script list isn't readable.";
    logmsg("first row: name at 0x%llx, size %llu, script at 0x%llx", (unsigned long long)r[0], (unsigned long long)r[1], (unsigned long long)r[2]);
    if (r[1] < 0x48 || r[1] > 32 * 1024 * 1024) return "I stopped, because the script list isn't where it should be.";
    log_place("its name", r[0]);
    g_game = script_piece(g_maps, g_map_count, r[0]);
    if (g_game) logmsg("this piece is allowed now: 0x%llx-0x%llx", (unsigned long long)g_game->start, (unsigned long long)g_game->end);
    logmsg("reading the first name");
    if (!read_text(game_read, &pid, r[0], name, sizeof(name)) || !is_script_name(name)) return "I stopped, because the first script has no readable name.";
    logmsg("first script: %s", name);
    if (not_safe(g_maps, g_map_count, g_game, r[2], (size_t)r[1])) { log_place("its script", r[2]); return "I stopped, because the first script isn't readable the safe way."; }
    return NULL;
}

#ifdef LOADER
static span g_again[MAX_MAPS];
static uint64_t g_base;
extern const uint8_t our_script[], our_script_end[];
static struct { uint64_t pointer_at, own, ours, name; } g_swap;    /* what has to be undone later */
/* A match can only be told from the main menu by its memory: about 9,300 pieces at the menu and
   36,600 in a match, on a real console in every log so far. The script list looks the same. */
#ifndef IN_MATCH
#define IN_MATCH   18000
#endif
#define LOOK_EVERY 10                  /* seconds */
#define WAIT_LOAD  (60 * 60)           /* seconds until the match has to be loaded */
#define SETTLE     30                  /* seconds the match gets before anything is touched */
#define TRIES      40                  /* looks for a calm moment after that */

static bool read_script(pid_t pid, uint64_t at, uint8_t out[SCRIPT_SIZE])
{
    for (size_t i = 0; i < SCRIPT_SIZE; i += 116)
        if (!game_read(&pid, at + i, out + i, 116)) return false;
    return true;
}

/* Is the game still the same one, just as calm, with the script's piece where it was? The right
   to read is given back while the system is asked for the memory map. */
static bool still_calm(pid_t pid, uint64_t at)
{
    uint64_t base = 0;
    reading_end();
    const int n = read_maps(pid, g_again, &base), change = n > g_map_count ? n - g_map_count : g_map_count - n;
    logmsg("just before writing: base 0x%llx, %d pieces of memory", (unsigned long long)base, n);
    if (!reading_begin()) { logmsg("the right to read is gone"); return false; }
    if (n <= 0 || base != g_base || change > QUIET) return false;
    for (int i = 0; i < n; i++)
        if (at >= g_again[i].start && at + SCRIPT_SIZE <= g_again[i].end)
            return not_safe(g_again, n, script_piece(g_again, n, at), at, SCRIPT_SIZE) == NULL;
    return false;
}

/* Puts our script in memory of its own and makes the game's list lead to it. Nothing is changed
   unless the game's script is exactly the one we know and nothing has changed meanwhile. */
static const char *put_script(pid_t pid, const t7_state *s)
{
    static uint8_t game[SCRIPT_SIZE], again[SCRIPT_SIZE];
    const size_t len = (size_t)(our_script_end - our_script);
    const uint64_t pointer_at = s->entry + 0x10;
    uint64_t row[3], where = 0;
    if (s->len != SCRIPT_SIZE || !read_script(pid, s->buffer, game)) return "I changed nothing, because the script isn't the one I know.";
    if (memcmp(game + 0x0c, our_script + 0x0c, 0x3c) == 0) {
        /* The game's own script stands right behind its name. Find it, so it can go back there. */
        uint8_t own[SCRIPT_SIZE];
        if (game_read(&pid, s->entry, row, sizeof(row)) && row[2] == s->buffer)
            for (uint64_t at = (row[0] + strlen(T7_SCRIPT) + 8) & ~7ull; at < row[0] + 256; at += 8)
                if (read_script(pid, at, own) && !not_known(own, SCRIPT_SIZE)) {
                    g_swap.pointer_at = pointer_at; g_swap.own = at; g_swap.name = row[0]; g_swap.ours = s->buffer;
                    break;
                }
        if (!g_swap.ours) return "The menu is already in. After playing, close Black Ops 3 from the PS5 home screen.";
        return g_map_count > IN_MATCH ? "The menu is already in this match." : "The menu is already in. " NOW;
    }
    if (s->mode != 15 || s->zm || s->mp || s->cp) return "This isn't the main menu, so I changed nothing. Go to the main menu and send me again.";
    if (g_map_count > IN_MATCH) return "This looks like a match, so I changed nothing. Send me at the main menu. If you are there, close Black Ops 3, open it and send me again.";
    const char *why = not_known(game, SCRIPT_SIZE);
    if (why) { logmsg("not the script we know: %s", why); return "I changed nothing, because the script isn't the one I know."; }
    logmsg("this is the script we know, ours has %zu bytes", len);
    uint8_t *ours = malloc(len);
    if (!ours) return "I changed nothing, because there isn't enough memory.";
    memcpy(ours, our_script, len);
    memcpy(ours + 8, game + 8, 4);                  /* the game compares this checksum */
    const char *stop = NULL;
    if (!still_calm(pid, s->buffer)) stop = "The game is busy or loading, so I changed nothing. Send me again when nothing is loading.";
    else if (!game_read(&pid, s->entry, row, sizeof(row)) || row[1] != SCRIPT_SIZE || row[2] != s->buffer || !read_script(pid, s->buffer, again) || memcmp(game, again, SCRIPT_SIZE))
        stop = "The game changed the script meanwhile, so I changed nothing.";
    if (stop) { free(ours); return stop; }
    reading_end();
    const swap_result r = place_script(pid, pointer_at, s->buffer, ours, len, &where, say);
    free(ours);
    const bool seen = reading_begin() && game_read(&pid, pointer_at, &row[2], 8);
    logmsg("the list now leads to 0x%llx%s", seen ? (unsigned long long)row[2] : 0ull, !seen ? " (not readable)" : row[2] == where ? ", ours" : row[2] == s->buffer ? ", the game's own" : "");
    if (r == CHANGED && seen && row[2] == where) { g_swap.pointer_at = pointer_at; g_swap.own = s->buffer; g_swap.name = row[0]; g_swap.ours = where; }
    if (r == CHANGED && seen && row[2] == where) return "The menu is in. " NOW;
    if (r == SAME && seen && row[2] == s->buffer) return "The PS5 didn't let me put the menu in. Nothing was changed.";
    return "Something went wrong. Please close Black Ops 3 now.";
}
#endif

#ifndef LOADER
/* What is found, for the PC. Each part: four letters, a number, a size, then the bytes. */
static uint8_t *g_out;
static size_t g_out_len;
static pid_t g_pid;
static int g_listed, g_zm;
static uint64_t g_seen[4096];          /* the scripts that are listed already */
#define OUT_MAX (32u << 20)

static uint8_t *part(const char *kind, uint64_t number, size_t len)
{
    if (!g_out || len > OUT_MAX || g_out_len + 16 + len > OUT_MAX) return NULL;
    uint8_t *p = g_out + g_out_len;
    const uint32_t size = (uint32_t)len;
    memcpy(p, kind, 4); memcpy(p + 4, &size, 4); memcpy(p + 8, &number, 8);
    g_out_len += 16 + len;
    return p + 16;
}

static bool more_read(uint64_t addr, uint8_t *out, size_t len)
{
    for (size_t done = 0; done < len;) {
        const size_t n = len - done < 128 ? len - done : 128;
        if (!game_read(&g_pid, addr + done, out + done, n)) return false;
        done += n;
    }
    return true;
}

/* The tables of functions a script has and uses, not the script itself. */
static void list_script(const char *name, uint64_t at, size_t len)
{
    uint8_t h[0x48];
    if (len < sizeof(h) || !more_read(at, h, sizeof(h))) return;
    uint32_t o[12];
    uint16_t n[3];
    memcpy(o, h + 8, sizeof(o)); memcpy(n, h + 0x38, sizeof(n));
    uint8_t *p = part("NAME", len, strlen(name));
    if (!p) return;
    memcpy(p, name, strlen(name));
    if ((p = part("HEAD", at, sizeof(h)))) memcpy(p, h, sizeof(h));
    const size_t exports = (size_t)n[1] * 20;
    uint32_t end = (uint32_t)len;                   /* the imports go up to the next table */
    for (int i = 1; i < 10; i++) if (o[i] > o[7] && o[i] < end) end = o[i];
    const struct { const char *kind; uint32_t at; size_t len; } t[2] = { { "EXPO", o[6], exports }, { "IMPO", o[7], n[2] && end > o[7] ? end - o[7] : 0 } };
    for (int i = 0; i < 2; i++) {
        if (!t[i].len || t[i].at > len || t[i].len > len - t[i].at) continue;
        const size_t before = g_out_len;
        if ((p = part(t[i].kind, t[i].at, t[i].len)) && !more_read(at + t[i].at, p, t[i].len)) g_out_len = before;
    }
    if (g_listed < 4096) g_seen[g_listed] = at;
    g_listed++;
    if (strlen(name) > 11 && strncasecmp(name + 8, "zm", 2) == 0 && (name[10] == '/' || name[10] == '\\')) g_zm++;
}

/* A row of the script list can be anywhere in the game's data. This one has the shape of a row, so
   it is looked at after the search. */
static struct { uint64_t at, name, len, script; } g_rows[4096];
static int g_row_count;

static void maybe_row(uint64_t at, const uint8_t *bytes)
{
    uint64_t r[3];
    memcpy(r, bytes, sizeof(r));
    if (!g_game || r[0] < g_game->start || r[0] >= g_game->start + 0x800000000ull || !script_shape(r[0], r[2]) || r[1] < 0x40 || r[1] > (32u << 20) || g_row_count >= 4096) return;
    for (int i = 0; i < g_listed && i < 4096; i++) if (g_seen[i] == r[2]) return;
    for (int i = 0; i < g_row_count; i++) if (g_rows[i].script == r[2]) return;
    g_rows[g_row_count].at = at; g_rows[g_row_count].name = r[0]; g_rows[g_row_count].len = r[1]; g_rows[g_row_count++].script = r[2];
}

static void list_other_rows(uint64_t base)
{
    int good = 0;
    for (int i = 0; i < g_row_count; i++) {
        char name[96];
        if (!may_read(g_rows[i].name, g_rows[i].script, (size_t)g_rows[i].len) || !read_text(game_read, &g_pid, g_rows[i].name, name, sizeof(name)) || !is_script_name(name)) continue;
        if (good++ < 8) logmsg("  a script row at +0x%llx: %s", (unsigned long long)(g_rows[i].at - base), name);
        list_script(name, g_rows[i].script, (size_t)g_rows[i].len);
    }
    logmsg("%d places look like script rows, %d are", g_row_count, good);
}

/* The game's tables of built-in functions hold the numbers of their names. Looks for some that
   every version has, and takes along what stands around them. */
static void list_builtins(uint64_t base)
{
    /* iprintlnbold, randomint, setmodel, attach, getattachsize, getattachmodelname, and the ones the
       first list didn't have: setspeed, setvehgoalpos, setvehvelocity, setturrettargetent,
       setphysacceleration, setangularvelocity, clearvehgoalpos, pathmode, settext, setlookatent,
       setphysparams, allowpitchangle, setfreecameralockonallowed, pathfixedoffsetclear,
       pathvariableoffsetclear, reportlootreward */
    static const uint32_t known[] = { 0x2e4b8c78, 0x26299103, 0xe48f905e, 0x8ff2374e, 0xb6009d8b, 0xe6dcb6d2,
        0x333fd8f0, 0xc985552d, 0x5ba4a2fd, 0x3488d445, 0x04f3c597, 0xd064aa4a, 0xada64136, 0x86e828e1,
        0xf6181aca, 0xdf42c640, 0x4fe250b9, 0x3309efef, 0x4db1ef36, 0x22804e16, 0x546acb2c, 0xfac43b6c };
    enum { KNOWN_COUNT = sizeof(known) / sizeof(known[0]) };
    static uint8_t b[1 << 18];
    static uint64_t hits[256];
    int count = 0;
    size_t looked = 0;
    logmsg("looking for the built-in functions");
    for (int i = 0; i < g_map_count; i++) {
        const span *m = &g_maps[i];
        if (m->start < base || m->start >= base + 0x14000000 || not_safe(g_maps, g_map_count, NULL, m->start, m->end - m->start)) continue;
        logmsg("  in 0x%llx-0x%llx, permission 0x%x, type %d", (unsigned long long)m->start, (unsigned long long)m->end, m->prot, m->type);
        size_t step;                                /* pieces overlap a little, a row can be on the edge */
        for (uint64_t at = m->start; at < m->end && looked < (400u << 20); at += step) {
            const size_t n = m->end - at < sizeof(b) ? (size_t)(m->end - at) : sizeof(b);
            step = n < sizeof(b) ? n : n - 32;
            memset(b, 0, n);
            g_reads++;
            if (!mem_read(g_pid, at, b, n)) continue;
            looked += step;
            for (size_t k = 0; k < step && k + 24 <= n; k += 8) maybe_row(at + k, b + k);
            for (size_t k = 0; k < step && k + 4 <= n; k += 4) {
                uint32_t v;
                memcpy(&v, b + k, 4);
                for (int w = 0; w < KNOWN_COUNT; w++) if (v == known[w] && count < 256) { hits[count++] = at + k; logmsg("  number %d at +0x%llx", w, (unsigned long long)(at + k - base)); }
            }
        }
    }
    logmsg("%zu MB looked through, %d places", looked >> 20, count);
    uint64_t done = 0;                              /* the maps are in order, so the places are too */
    for (int i = 0; i < count; i++) {
        for (int k = 0; k < g_map_count; k++) {
            if (hits[i] < g_maps[k].start || hits[i] >= g_maps[k].end) continue;
            uint64_t from = hits[i] - g_maps[k].start > 0x10000 ? hits[i] - 0x10000 : g_maps[k].start, to = g_maps[k].end - hits[i] > 0x10000 ? hits[i] + 0x10000 : g_maps[k].end;
            if (from < done) from = done;
            from &= ~7ull;
            if (to <= from) break;
            const size_t before = g_out_len;
            uint8_t *p = part("TABL", from - base, (size_t)(to - from));
            if (p && !more_read(from, p, (size_t)(to - from))) g_out_len = before;
            done = to;
            break;
        }
    }
}

static bool save_list(void)
{
    const int fd = open(LIST_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return false;
    size_t done = 0;
    while (done < g_out_len) {
        const ssize_t n = write(fd, g_out + done, g_out_len - done);
        if (n <= 0) break;
        done += (size_t)n;
    }
    fsync(fd); close(fd);
    logmsg("list: %d scripts, %zu of %zu bytes saved", g_listed, done, g_out_len);
    return done == g_out_len;
}
#endif

/* Everything that reads from the game. Returns what to tell the user. */
static const char *look(pid_t pid, uint64_t list, bool is_first)
{
    static char text[200];
#ifdef LOADER
    const row_fn each = NULL;
    const bool go_on = false;
#else
    const row_fn each = list_script;
    const bool go_on = true;
    const uint64_t base = list - (is_first ? T7_LIST_0100 : T7_LIST_0133);
    g_pid = pid; g_out_len = 0; g_listed = g_zm = g_row_count = 0;
    g_out = malloc(OUT_MAX);
    if (!g_out) return "There isn't enough memory for the list.";
#endif
    t7_state s;
    log_place("script list", list);
    if (is_first) { const char *stop = first_script(pid, list); if (stop) return stop; }
    if (!t7_look(game_read, &pid, list, is_first, go_on, may_read, each, say, &s)) {
        uint64_t name = 0;
        if (game_read(&pid, list, &name, sizeof(name))) log_place("its first name", name);
        return "I stopped, because the script list isn't readable the safe way. The log says why.";
    }
    logmsg("%d scripts loaded: %d Zombies, %d Multiplayer, %d Campaign. Mode: %s. First: %s", s.scripts, s.zm, s.mp, s.cp, t7_mode(s.mode), s.first);
    logmsg("%d rows with names in memory that was left alone", s.unread);
    for (int i = 0; i < 12 && g_left[i].rows; i++) {
        const span *p = g_left[i].piece < 0 ? NULL : &g_maps[g_left[i].piece];
        logmsg("  %d in %s 0x%llx-0x%llx, permission 0x%x, type %d", g_left[i].rows, p ? "piece" : "no piece", p ? (unsigned long long)p->start : 0ull, p ? (unsigned long long)p->end : 0ull, p ? p->prot : 0, p ? p->type : 0);
    }
#ifndef LOADER
    save_list();                                    /* already on the disk before the second part */
    list_builtins(base);
    list_other_rows(base);
    const bool saved = save_list();
    free(g_out);
    if (!saved) return "The list could not be saved.";
    snprintf(text, sizeof(text), g_zm ? "Done, %d scripts listed, %d of them for Zombies. Copy bo3-functions.bin and the log."
        : "Done, %d scripts listed, but none for Zombies. Copy bo3-functions.bin and the log.", g_listed, g_zm);
    return text;
#else
    if (!s.entry) { snprintf(text, sizeof(text), "Done, %d scripts seen (%s). Our script isn't loaded here.", s.scripts, t7_mode(s.mode)); return text; }
    logmsg("our script: row at 0x%llx, size %d", (unsigned long long)s.entry, s.len);
    log_place("script place", s.buffer);
    if (!t7_head(game_read, &pid, &s)) return "Done, but the script itself isn't readable the safe way. The log says why.";
    logmsg("header 0x%016llx, checksum 0x%08x, script version 0x%02x (01.33 has 0x1c), %s", (unsigned long long)s.magic, s.crc, (unsigned)(s.magic >> 56), s.good ? "GOOD" : "not the script we expect");
    return put_script(pid, &s);
#endif
}

/* Two looks at the memory map. While a match loads the game adds and removes many pieces. */
static bool is_quiet(pid_t pid, uint64_t *base)
{
    uint64_t before_base = 0;
    const int before = read_maps(pid, g_maps, &before_base);
    if (before <= 0 || !before_base) { logmsg("memory map: %s", before < 0 ? "not in order" : "not given"); return false; }
    usleep(3000000);
    g_map_count = read_maps(pid, g_maps, base);
    logmsg("pid %d, base 0x%llx, %d pieces of memory, 3 s earlier %d", pid, (unsigned long long)*base, g_map_count, before);
    const int change = g_map_count > before ? g_map_count - before : before - g_map_count;
    return g_map_count > 0 && *base == before_base && change <= QUIET;
}

#ifdef LOADER
/* The map changes all the time, so the pieces that may be read are looked up again after it was
   asked for: the one with the game's scripts, and the one the game gave us for ours. */
static bool allow_again(pid_t pid)
{
    g_game = NULL; g_more_count = 0;
    if (g_map_count <= 0) return false;
    g_game = script_piece(g_maps, g_map_count, g_swap.own);
    const span *p = script_piece(g_maps, g_map_count, g_swap.ours);
    if (p && p != g_game && !(g_swap.ours % 0x4000)) g_more[g_more_count++] = p;
    (void)pid;
    return !closed(g_swap.pointer_at, 8) && !closed(g_swap.own, SCRIPT_SIZE) && !closed(g_swap.ours, (size_t)(our_script_end - our_script));
}

/* When the game loads a script it writes into it, for example where the functions are that it uses.
   Compares 24 places all over ours with what was put there. How many differ, -1: not readable. */
static int written_into(pid_t pid)
{
    uint32_t table;
    uint16_t count;
    int places = 0, differ = 0;
    memcpy(&table, our_script + 0x24, 4); memcpy(&count, our_script + 0x3c, 2);
    if (!reading_begin()) return -1;
    const uint8_t *row = our_script + table;
    for (int i = 0; i < count; i++) {
        uint16_t uses;
        uint32_t at;
        uint8_t now[24];
        memcpy(&uses, row + 8, 2); memcpy(&at, row + 12, 4);
        row += 12 + 4u * uses;
        if (!uses || (count > 24 && i % (count / 24)) || places == 24) continue;
        if (!game_read(&pid, g_swap.ours + at, now, sizeof(now))) { places = 0; break; }
        places++;
        differ += memcmp(now, our_script + at, sizeof(now)) != 0;
    }
    reading_end();
    logmsg("the game has written into our script at %d of %d places", differ, places);
    return places ? differ : -1;
}

/* Everything as we left it? Then the list leads to the game's own script again. */
static bool give_back(pid_t pid)
{
    uint64_t row[3] = { 0 };
    uint8_t own[SCRIPT_SIZE];
    if (!allow_again(pid)) { logmsg("not everything is readable the safe way now"); return false; }
    if (!reading_begin()) return false;
    const bool same = game_read(&pid, g_swap.pointer_at - 0x10, row, sizeof(row)) && row[0] == g_swap.name && row[1] == SCRIPT_SIZE && read_script(pid, g_swap.own, own) && !not_known(own, SCRIPT_SIZE);
    reading_end();
    if (same && row[2] == g_swap.own) { logmsg("the list already leads to the game's own script"); return true; }
    if (!same || row[2] != g_swap.ours) { logmsg("the list isn't as we left it"); return false; }
    return lead_back(pid, g_swap.pointer_at, g_swap.ours, g_swap.own, say) == CHANGED;
}

static bool still_runs(pid_t pid)
{
    char title[17];
    return title_of(pid, title) && strcmp(title, TITLE_ID) == 0;
}

#define NOT_BACK "I couldn't make leaving the match safe. After playing, close Black Ops 3 from the PS5 home screen."
/* Our script only fits Zombies: the main menu, Multiplayer or Campaign could crash when they load
   it. So the game gets its own back as soon as the match has loaded ours. What runs keeps running. */
static const char *after_loading(pid_t pid)
{
    uint64_t base = 0;
    g_map_count = read_maps(pid, g_maps, &base);
    if (base != g_base || !allow_again(pid)) { log_place("our script", g_swap.ours); return NOT_BACK; }
    logmsg("waiting for the match, %d pieces of memory now", g_map_count);
    bool match = false;
    for (int waited = 0; waited < WAIT_LOAD && !match; waited += LOOK_EVERY) {
        usleep(LOOK_EVERY * 1000000u);
        if (!still_mine()) return NULL;
        if (!still_runs(pid)) { logmsg("the game was closed"); return NULL; }
        match = read_maps(pid, g_maps, &base) > IN_MATCH;
    }
    logmsg(match ? "a match is loading" : "no match in an hour");
    if (match) usleep(SETTLE * 1000000u);
    for (int i = 0; i < TRIES; i++) {
        if (!still_mine()) return NULL;
        if (!still_runs(pid)) { logmsg("the game was closed"); return NULL; }
        if (!is_quiet(pid, &base)) { usleep(5000000); continue; }
        if (base != g_base || !allow_again(pid)) return NOT_BACK;
        /* Still loading, and our script comes later? Then wait, but not for ever. */
        if (match && written_into(pid) <= 0 && i < TRIES / 2) { usleep(5000000); continue; }
        if (!give_back(pid)) return NOT_BACK;
        return match ? "All set. You can leave this match when you want. For the next match, send me again at the main menu."
            : "No match was started, so I took the menu out again. Send me again before you play Zombies.";
    }
    return NOT_BACK;
}
#endif

int main(void)
{
    own_rights();
    mkdir(DIR_PATH, 0777);
    take_over();
    g_start = now_ms();
    const uint32_t fw = kernel_get_fw_version();
#ifdef LOADER
    const char *what = "Puts the Zombies menu in place of one small script at the main menu.";
#else
    const char *what = "Lists the functions, the game is not changed.";
#endif
    logmsg("=== XyraLScripts " NAME " " VERSION ", firmware %x.%02x. %s", fw >> 24, (fw >> 16) & 0xff, what);

    const char *result;
    char version[16] = "";
    uint64_t base = 0, list = 0;
    log_version(TITLE_ID, version, sizeof(version));
    if (strcmp(version, "01.00") == 0) list = T7_LIST_0100;
#ifndef LOADER
    if (strcmp(version, "01.33") == 0) list = T7_LIST_0133;
#endif
    const pid_t pid = list ? find_game() : 0;
    if (!list) result = KNOWN;
    else if (!pid) result = "Black Ops 3 isn't running. Start it, wait at the menu, then send me again.";
    else if (!is_quiet(pid, &base) && !is_quiet(pid, &base) && !is_quiet(pid, &base)) result = "The game is busy or loading, so I didn't look. Send me again when nothing is loading.";
    else {
#ifdef LOADER
        g_base = base;
#endif
        logmsg("asking for the right to read");
        if (reading_begin()) result = look(pid, base + list, list == T7_LIST_0100); else result = "I didn't get the right to read the game.";
        reading_end();
        logmsg("%d reads, %d places not read", g_reads, g_refused);
    }
    notify(result);
#ifdef LOADER
    if (g_swap.ours) { result = after_loading(pid); if (result) notify(result); }
#endif
    logmsg("=== finished");
    if (still_mine()) unlink(LOCK_PATH);
    return 0;
}
