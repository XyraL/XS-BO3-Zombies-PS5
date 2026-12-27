/* Writing into another process, the way our BO2 loader does it: as its debugger. The other way,
 * mdbg's write, reports success on newer firmware and copies nothing. Permissions of the game's
 * memory are never changed: the SDK edits those without a lock, which has frozen consoles.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <machine/reg.h>
#include <sys/ptrace.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>
#include <ps5/kernel.h>
#include "write.h"

#define AUTHID_DEBUGGER 0x4800000000010003ull
#define NID_GETPID "HoLVWNanBBc"
#define CALL_GETPID 20              /* the console's own numbers and flags */
#define CALL_MUNMAP 73
#define CALL_MMAP   477
#define READ_WRITE  3
#define PRIVATE_ANONYMOUS 0x1002
#define BLOCK 0x4000ull
#define REACH 0x7FFF0000ull         /* the game keeps 32 bit distances between scripts */

static int debugger(int op, pid_t pid, void *addr, int data) { return (int)syscall(SYS_ptrace, op, pid, addr, data); }

/* 0: stopped, 1: not yet, -1: gone */
static int wait_stopped(pid_t pid, int ms)
{
    for (int waited = 0; waited <= ms; waited += 5) {
        int status = 0;
        const pid_t r = waitpid(pid, &status, WNOHANG);
        if (r == pid) return WIFSTOPPED(status) ? 0 : -1;
        if (r < 0 && errno != EINTR) return -1;
        usleep(5000);
    }
    return 1;
}

static bool copy(int op, pid_t pid, uint64_t at, void *buf, size_t len)
{
    for (size_t done = 0; done < len;) {
        struct ptrace_io_desc io = { .piod_op = op, .piod_offs = (void *)(uintptr_t)(at + done), .piod_addr = (uint8_t *)buf + done, .piod_len = len - done };
        if (debugger(PT_IO, pid, &io, 0) != 0 || io.piod_len == 0 || io.piod_len > len - done) return false;
        done += io.piod_len;
    }
    return true;
}

static bool holds(pid_t pid, uint64_t at, const void *what, size_t len)
{
    uint8_t *now = malloc(len);
    bool same = now != NULL;
    for (int fill = 0; same && fill < 2; fill++) {
        memset(now, fill ? 0x5A : 0xA5, len);
        same = copy(PIOD_READ_D, pid, at, now, len) && memcmp(now, what, len) == 0;
    }
    free(now);
    return same;
}

/* The game itself makes a system call: one of its threads runs the instruction inside its own
   getpid, step by step until that returns, and then gets its registers back. */
static bool g_lost;                 /* the registers could not be put back */
static long game_call(pid_t pid, uint64_t getpid_at, long number, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f)
{
    struct reg saved, r;
    long result = -1;
    if (g_lost || debugger(PT_GETREGS, pid, &saved, 0) != 0) return -1;
    r = saved;
    r.r_rip = (int64_t)(getpid_at + 0xA);
    r.r_rax = number;
    r.r_rdi = (int64_t)a; r.r_rsi = (int64_t)b; r.r_rdx = (int64_t)c;
    r.r_r10 = (int64_t)d; r.r_r8 = (int64_t)e; r.r_r9 = (int64_t)f;
    if (debugger(PT_SETREGS, pid, &r, 0) == 0)
        for (int i = 0; i < 200; i++) {
            if (debugger(PT_STEP, pid, (void *)1, 0) != 0 || wait_stopped(pid, 1000) != 0 || debugger(PT_GETREGS, pid, &r, 0) != 0) break;
            if (r.r_rsp > saved.r_rsp) { result = (long)r.r_rax; break; }
        }
    if (debugger(PT_SETREGS, pid, &saved, 0) != 0) g_lost = true;
    return result;
}

static uint64_t apart(uint64_t a, uint64_t b) { return a > b ? a - b : b - a; }

static uint64_t get_memory(pid_t pid, uint64_t near, size_t len, void (*say)(const char *))
{
    static const int64_t from[] = { -0x10000000ll, 0x10000000ll, -0x40000000ll };
    char text[120];
    uint64_t call = (uint64_t)kernel_dynlib_resolve(pid, 0x2001, NID_GETPID);
    if (!call) call = (uint64_t)kernel_dynlib_resolve(pid, 0x1, NID_GETPID);
    if (!call) { say("the game's system calls weren't found"); return 0; }
    /* A thread that was inside a system call can spoil the first one. */
    bool works = false;
    for (int i = 0; i < 5 && !works; i++) works = game_call(pid, call, CALL_GETPID, 0, 0, 0, 0, 0, 0) == pid;
    if (!works) { say("the game doesn't answer system calls"); return 0; }
    for (size_t i = 0; i < sizeof(from) / sizeof(from[0]); i++) {
        const uint64_t at = (uint64_t)game_call(pid, call, CALL_MMAP, (near + (uint64_t)from[i]) & ~(BLOCK - 1), len, READ_WRITE, PRIVATE_ANONYMOUS, (uint64_t)-1, 0);
        snprintf(text, sizeof(text), "memory from the game: 0x%llx, %zu bytes", (unsigned long long)at, len);
        say(text);
        if (at < 0x10000 || at >= 0x80000000000ull || at % BLOCK) continue;       /* an error number */
        if (apart(at, near) < REACH && apart(at + len, near) < REACH) return at;
        game_call(pid, call, CALL_MUNMAP, at, len, 0, 0, 0, 0);
    }
    return 0;
}

static bool let_go(pid_t pid)
{
    for (int i = 0; i < 50; i++) {
        if (debugger(PT_DETACH, pid, (void *)1, 0) == 0) return true;
        if (errno == ESRCH) return true;        /* there is nothing left to let go */
        usleep(10000);
    }
    return false;
}

/* With the game paused. The game's list is touched last, when everything else is in place. */
static swap_result put_in(pid_t pid, uint64_t pointer_at, uint64_t old, const uint8_t *script, size_t len, uint64_t *where, void (*say)(const char *))
{
    if (!holds(pid, pointer_at, &old, 8)) { say("the debugger can't read the list, or it changed"); return SAME; }
    uint64_t at = get_memory(pid, old, (len + BLOCK - 1) & ~(BLOCK - 1), say);
    if (g_lost) return UNSURE;
    if (!at) { say("no memory near the scripts"); return SAME; }
    say("writing the script");
    if (!copy(PIOD_WRITE_D, pid, at, (void *)(uintptr_t)script, len) || !holds(pid, at, script, len)) { say("the script didn't arrive"); return SAME; }
    say("changing the list");
    const bool wrote = copy(PIOD_WRITE_D, pid, pointer_at, &at, 8);
    if (holds(pid, pointer_at, &at, 8)) { *where = at; return CHANGED; }
    say(wrote ? "the list didn't change as it should" : "the list can't be changed");
    if (holds(pid, pointer_at, &old, 8)) return SAME;
    return copy(PIOD_WRITE_D, pid, pointer_at, &old, 8) && holds(pid, pointer_at, &old, 8) ? SAME : UNSURE;
}

typedef struct { uint64_t pointer_at, old; const uint8_t *script; size_t len; uint64_t *where; } job;

static swap_result point_back(pid_t pid, const job *j, void (*say)(const char *))
{
    uint64_t from = *j->where, to = j->old;
    if (!holds(pid, j->pointer_at, &from, 8)) { say("the list doesn't lead to our script any more"); return SAME; }
    const bool wrote = copy(PIOD_WRITE_D, pid, j->pointer_at, &to, 8);
    if (holds(pid, j->pointer_at, &to, 8)) return CHANGED;
    say(wrote ? "the list didn't change as it should" : "the list can't be changed");
    if (holds(pid, j->pointer_at, &from, 8)) return SAME;
    return copy(PIOD_WRITE_D, pid, j->pointer_at, &from, 8) && holds(pid, j->pointer_at, &from, 8) ? SAME : UNSURE;
}

/* Pauses the game, does the one thing (put our script in, or point back) and lets the game go on. */
static swap_result paused(pid_t pid, const job *j, void (*say)(const char *))
{
    char text[120];
    swap_result result = SAME;
    const pid_t self = getpid();
    const uint64_t authid = kernel_get_ucred_authid(self);
    g_lost = false;
    if (!authid || kernel_set_ucred_authid(self, AUTHID_DEBUGGER) != 0) { say("no debugger rights"); return SAME; }

    say("pausing the game");
    if (debugger(PT_ATTACH, pid, NULL, 0) != 0) {
        snprintf(text, sizeof(text), "it can't be paused, error %d", errno);
        kernel_set_ucred_authid(self, authid);
        say(text);
        return SAME;
    }
    const int stopped = wait_stopped(pid, 2000);
    if (stopped == 0) result = j->script ? put_in(pid, j->pointer_at, j->old, j->script, j->len, j->where, say) : point_back(pid, j, say);
    else say(stopped > 0 ? "the game didn't pause" : "the game is gone");
    const bool free_again = let_go(pid);
    kernel_set_ucred_authid(self, authid);
    say(!free_again ? "the game could not be let go" : g_lost ? "the game's registers could not be put back" : "the game goes on");
    return free_again && !g_lost ? result : UNSURE;
}

swap_result place_script(pid_t pid, uint64_t pointer_at, uint64_t old, const uint8_t *script, size_t len, uint64_t *where, void (*say)(const char *))
{
    const job j = { pointer_at, old, script, len, where };
    return paused(pid, &j, say);
}

swap_result lead_back(pid_t pid, uint64_t pointer_at, uint64_t from, uint64_t to, void (*say)(const char *))
{
    const job j = { pointer_at, to, NULL, 0, &from };
    return paused(pid, &j, say);
}
