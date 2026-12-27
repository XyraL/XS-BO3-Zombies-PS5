/* Tests of the loader, on the same pretend game and with a pretend debugger. Included by run.c. */
#define syscall fake_syscall
#define waitpid fake_waitpid
#define usleep fake_sleep
static long fake_syscall(long nr, int op, pid_t pid, void *addr, int data);
static pid_t fake_waitpid(pid_t pid, int *status, int options);
#include <sys/wait.h>
#include "../src/write.c"
#undef syscall
#undef waitpid
#undef usleep
#define OWN_AUTHID 0x1234ull
uint64_t fake_authid = OWN_AUTHID;

/* duplicaterender_mgr.gsc of version 01.00, from the log of loader v0.1 */
static const uint8_t REAL[SCRIPT_SIZE] = {
    0x80,0x47,0x53,0x43,0x0d,0x0a,0x00,0x1b,0xe7,0x17,0x35,0xa8,0x15,0x01,0x00,0x00,0xc4,0x01,0x00,0x00,0x29,0x01,0x00,0x00,0xc4,0x01,0x00,0x00,0xd0,0x01,0x00,0x00,
    0x7c,0x01,0x00,0x00,0xa4,0x01,0x00,0x00,0xd0,0x01,0x00,0x00,0xd0,0x01,0x00,0x00,0x53,0x00,0x00,0x00,0xee,0x00,0x00,0x00,0x01,0x00,0x02,0x00,0x02,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x05,0x00,0x00,0x00,0x73,0x63,0x72,0x69,0x70,0x74,0x73,0x2f,0x73,0x68,0x61,0x72,0x65,0x64,0x2f,0x63,0x61,0x6c,0x6c,0x62,0x61,0x63,0x6b,0x73,
    0x5f,0x73,0x68,0x61,0x72,0x65,0x64,0x00,0x73,0x63,0x72,0x69,0x70,0x74,0x73,0x2f,0x73,0x68,0x61,0x72,0x65,0x64,0x2f,0x63,0x6c,0x69,0x65,0x6e,0x74,0x66,0x69,0x65,
    0x6c,0x64,0x5f,0x73,0x68,0x61,0x72,0x65,0x64,0x00,0x73,0x63,0x72,0x69,0x70,0x74,0x73,0x2f,0x73,0x68,0x61,0x72,0x65,0x64,0x2f,0x6d,0x61,0x74,0x68,0x5f,0x73,0x68,
    0x61,0x72,0x65,0x64,0x00,0x73,0x63,0x72,0x69,0x70,0x74,0x73,0x2f,0x73,0x68,0x61,0x72,0x65,0x64,0x2f,0x73,0x79,0x73,0x74,0x65,0x6d,0x5f,0x73,0x68,0x61,0x72,0x65,
    0x64,0x00,0x73,0x63,0x72,0x69,0x70,0x74,0x73,0x2f,0x73,0x68,0x61,0x72,0x65,0x64,0x2f,0x75,0x74,0x69,0x6c,0x5f,0x73,0x68,0x61,0x72,0x65,0x64,0x00,0x64,0x75,0x70,
    0x6c,0x69,0x63,0x61,0x74,0x65,0x5f,0x72,0x65,0x6e,0x64,0x65,0x72,0x00,0x73,0x63,0x72,0x69,0x70,0x74,0x73,0x2f,0x73,0x68,0x61,0x72,0x65,0x64,0x2f,0x64,0x75,0x70,
    0x6c,0x69,0x63,0x61,0x74,0x65,0x72,0x65,0x6e,0x64,0x65,0x72,0x5f,0x6d,0x67,0x72,0x2e,0x67,0x73,0x63,0x00,0xc2,0x00,0x00,0x00,0xa5,0x00,0x00,0x00,0x8a,0x00,0x00,
    0x00,0x68,0x00,0x00,0x00,0x48,0x00,0x00,0x00,0x67,0x37,0x44,0x38,0x6c,0x4d,0x6c,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0d,0x00,0x0e,0x00,0x29,0x3b,0xb1,0x01,
    0x0a,0x2e,0x67,0x53,0x45,0x71,0x56,0x70,0xeb,0xd8,0x87,0x8c,0x00,0x00,0x00,0x00,0x61,0x34,0x4f,0x4e,0xdd,0x00,0x00,0x00,0x50,0x06,0x00,0x2f,0x34,0x75,0x31,0x73,
    0x66,0x61,0xf1,0x50,0x00,0x00,0x00,0x00,0x52,0x13,0x10,0x00,0x74,0x41,0x73,0x2b,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0d,0x00,0x10,0x00,0xd5,0x58,0x11,0xf5,
    0x38,0x01,0x00,0x00,0x61,0x95,0xc1,0x2d,0xcf,0xf9,0x38,0x1c,0x00,0x02,0x00,0x00,0x90,0x15,0xec,0x99,0x78,0x01,0x00,0x00,0xeb,0xd8,0x87,0x8c,0xcf,0xf9,0x38,0x1c,
    0x00,0x00,0x00,0x00,0xeb,0xd8,0x87,0x8c,0xcf,0xf9,0x38,0x1c,0x01,0x00,0x00,0x21,0x40,0x01,0x00,0x00,0x66,0x61,0xf1,0x50,0x8a,0x3b,0xa6,0xbe,0x01,0x00,0x04,0x02,
    0x58,0x01,0x00,0x00,0xdd,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x54,0x01,0x00,0x00 };
static uint8_t game_script[SCRIPT_SIZE];
static struct { int deny, garble_script, garble_list, garble_always, swap_script, swap_late, flag, no_attach, no_stop, dies, no_detach, slow_detach, small, spoiled, deaf, far, no_memory, no_calls, lose_regs, in_already, unwritten, deny_back, other_menu; } L;
static int list_writes, wrong, attached, stopped, polls, detaches, called, maps_made, maps_gone, steps;
static uint64_t room_at; static size_t room_size; static uint8_t *room;
static struct reg R; static const struct reg R0 = { .r_rip = 0x7001234, .r_rsp = 0x7ff000, .r_rax = 0x55, .r_rdi = 0x66, .r_rbx = 0x77 };
#define PLACE   0x4c680
#define GETPID  0x7002000
#define POINTER (list_at + BASE + 3 * ROW + 0x10)
#define OURS    ((size_t)(our_script_end - our_script))
static uint8_t *pointer(void);
static uint8_t *room_mem;
static void room_back(void)     /* the game has given nothing away yet */
{
    if (room_mem) { P[ROOM].mem = room_mem; room_mem = NULL; }
    P[ROOM].start = 0x13a0000000ull; P[ROOM].size = 0x100000;
}
static void room_is(uint64_t at, size_t size, uint8_t *mem)
{
    if (!room_mem) room_mem = P[ROOM].mem;
    P[ROOM].start = at; P[ROOM].size = size; P[ROOM].mem = mem;
}
/* The game loads our script, 20 s into the match: it writes where the functions are. */
static void game_loads(void)
{
    if (!room || !G.match || L.unwritten || T < G.match + 20000 || room[0x5618 + 9]) return;
    uint32_t t; uint16_t n; memcpy(&t, our_script + 0x24, 4); memcpy(&n, our_script + 0x3c, 2);
    const uint8_t *r = our_script + t;
    for (int i = 0; i < n; i++) {
        uint16_t uses; memcpy(&uses, r + 8, 2);
        for (int k = 0; k < uses; k++) { uint32_t to; memcpy(&to, r + 12 + 4 * k, 4); memset(room + to + 8, 0x77, 8); }
        r += 12 + 4u * uses;
    }
    room[0x5618 + 9] = 1;
    if (L.other_menu) pointer()[0] ^= 8;
}
static uint8_t *pointer(void) { return P[DATA].mem + (POINTER - P[DATA].start); }
static uint64_t leads_to(void) { uint64_t v; memcpy(&v, pointer(), 8); return v; }
static bool arrived(void)       /* the whole script, with the game's own checksum */
{
    return room && !memcmp(room, our_script, 8) && !memcmp(room + 8, REAL + 8, 4) && !memcmp(room + 12, our_script + 12, OURS - 12);
}
static void setup_script(void)
{
    memcpy(game_script, REAL, SCRIPT_SIZE);
    if (L.flag) game_script[L.flag] ^= 1;
    memcpy(P[DEVICE].mem + PLACE, L.in_already ? our_script : game_script, SCRIPT_SIZE);
    if (!G.no_script) put_raw(3, P[DEVICE].start + 0x100, SCRIPT_SIZE, P[DEVICE].start + PLACE);
    list_writes = wrong = attached = stopped = polls = detaches = called = maps_made = maps_gone = steps = 0;
    free(room); room = NULL; room_at = 0; R = R0;
}
static void before_read(uint64_t at)
{
    static int seen; if (!reads) seen = 0;
    game_loads();
    if (at != P[DEVICE].start + PLACE) return;
    seen++;                                     /* head 1-2, first full look 3-4, second 5-6 */
    if (seen == 5 && L.swap_script) P[DEVICE].mem[PLACE + 0x130] ^= 0x55;
}
intptr_t kernel_dynlib_resolve(pid_t pid, uint32_t handle, const char *nid)
{
    if (pid != 77 || !stopped || strcmp(nid, "HoLVWNanBBc")) wrong++;       /* only while nothing can change */
    return handle == 0x2001 && !L.no_calls ? GETPID : 0;
}
static void game_does_call(void)
{
    called++;
    if (L.deaf || (L.spoiled && called == 1)) { R.r_rax = 4; return; }
    if (R.r_rax == 20) { R.r_rax = 77; return; }
    if (R.r_rax == 477) {
        if (R.r_rdx != 3 || R.r_r10 != 0x1002 || R.r_r8 != -1 || R.r_r9 != 0 || R.r_rdi % 0x4000 || R.r_rsi % 0x4000 || (size_t)R.r_rsi < OURS) wrong++;
        if (L.no_memory) { R.r_rax = 12; return; }
        maps_made++;
        free(room); room_size = (size_t)R.r_rsi; room = calloc(1, room_size);
        room_at = L.far >= maps_made ? 0x700000000ull : (uint64_t)R.r_rdi;
        if (L.far < maps_made) room_is(room_at, room_size, room);
        R.r_rax = (int64_t)room_at; return;
    }
    if (R.r_rax == 73) { if ((uint64_t)R.r_rdi != room_at || (size_t)R.r_rsi != room_size) wrong++; maps_gone++; room_back(); free(room); room = NULL; room_at = 0; R.r_rax = 0; return; }
    wrong++;
}
static long fake_syscall(long nr, int op, pid_t pid, void *addr, int data)
{
    if (nr != SYS_ptrace || pid != 77 || rights || fake_authid != AUTHID_DEBUGGER) { wrong++; return -1; }
    if (op == PT_ATTACH) {
        if (L.no_attach) { errno = EPERM; return -1; }
        if (L.swap_late) pointer()[0] ^= 8;
        attached = 1; return 0;
    }
    if (!attached) { wrong++; errno = ESRCH; return -1; }
    if (op == PT_DETACH) {
        detaches++;
        if (L.no_detach || (L.slow_detach && detaches < 5)) { errno = EBUSY; return -1; }
        if (L.dies) { attached = 0; errno = ESRCH; return -1; }
        if (addr != (void *)1 || data != 0) wrong++;            /* it has to go on where it was, */
        if (!L.lose_regs && memcmp(&R, &R0, sizeof(R))) wrong++;    /* and as it was */
        attached = stopped = 0; return 0;
    }
    if (!stopped) { wrong++; return -1; }
    if (op == PT_GETREGS) { memcpy(addr, &R, sizeof(R)); return 0; }
    if (op == PT_SETREGS) { const struct reg *n = addr; if (L.lose_regs && called && n->r_rip == R0.r_rip) return -1; R = *n; return 0; }
    if (op == PT_STEP) {
        if (addr != (void *)1 || data != 0) wrong++;
        steps++; stopped = 0; polls = 2;
        if (R.r_rip == GETPID + 0xA) { game_does_call(); R.r_rip = GETPID + 0xC; }
        else if (R.r_rip == GETPID + 0xC) { R.r_rip = 0x1111; R.r_rsp += 8; }
        else wrong++;
        return 0;
    }
    struct ptrace_io_desc *io = addr;
    const uint64_t at = (uint64_t)(uintptr_t)io->piod_offs; const size_t len = io->piod_len;
    const bool list = at == POINTER && len == 8, in_room = room && at >= room_at && at + len <= room_at + room_size;
    if (op != PT_IO || (!list && !in_room)) { wrong++; return -1; }
    if (L.small && io->piod_len > 5000) io->piod_len = 5000;
    uint8_t *mem = list ? pointer() : room + (at - room_at);
    if (io->piod_op == PIOD_READ_D) { memcpy(io->piod_addr, mem, io->piod_len); return 0; }
    if (io->piod_op != PIOD_WRITE_D) { wrong++; return -1; }
    if (list && ++list_writes == 1 && !arrived()) wrong++;      /* never before the script is there */
    if (L.deny == 1 && list) return 0;                          /* says yes and does nothing */
    if (L.deny == 2 && list) { errno = EFAULT; return -1; }
    if (L.deny_back && list && list_writes > 1) { errno = EFAULT; return -1; }
    memcpy(mem, io->piod_addr, io->piod_len);
    if (list && ((L.garble_list && list_writes == 1) || L.garble_always)) mem[2] ^= 1;
    if (!list && L.garble_script) mem[io->piod_len / 2] ^= 1;
    return 0;
}
static pid_t fake_waitpid(pid_t pid, int *status, int options)
{
    if (pid != 77 || !(options & WNOHANG) || !attached) { wrong++; errno = ECHILD; return -1; }
    if (L.dies) { *status = 9; return pid; }
    if (L.no_stop || ++polls < 3) return 0;
    stopped = 1; *status = ((steps ? SIGTRAP : SIGSTOP) << 8) | 0x7f; return pid;
}
#define DONE "You can leave this match when you want"
#define NOT "I couldn't make leaving the match safe"
enum { UNTOUCHED, IN, ODD, BACK };
static void load(const char *what, int want_writes, int end)
{
    run();
    if (!g_swap.ours) OK(!strstr(said, DONE) && !strstr(said, NOT) && !strstr(slurp(), "waiting for the match"));
    OK(risky == 0); OK(outside == 0); OK(before == 0); OK(rights == 0); OK(T <= (G.closes ? G.closes + 45000 : 3700000)); OK(reads < 2500); OK(list_writes == want_writes); OK(wrong == 0);
    OK(attached == L.no_detach); OK(fake_authid == OWN_AUTHID); OK(access(LOCK_PATH, F_OK) != 0); LOG("=== finished");
    const uint64_t to = leads_to(), own = P[DEVICE].start + PLACE;
    if ((end == UNTOUCHED || end == BACK) && !G.no_script) OK(to == own);
    if (end == IN) { OK(to == room_at && (G.match || arrived()) && room_at % 8 == 0); OK((to > own ? to - own : own - to) < 0x7FFF0000ull); }
    if (!L.in_already && !L.swap_script) OK(!memcmp(P[DEVICE].mem + PLACE, game_script, SCRIPT_SIZE));      /* the game's own is never touched */
    const int w = list_writes, c = called, made = maps_made, gone = maps_gone; const long n = reads; char text[8192]; strcpy(text, said);
    uint8_t *mine[2] = { malloc(P[DEVICE].size), malloc(P[DATA].size) };
    memcpy(mine[0], P[DEVICE].mem, P[DEVICE].size); memcpy(mine[1], P[DATA].mem, P[DATA].size);
    srand(5); setup();                                          /* the same game, untouched */
    if (!G.no_script) memcpy(mine[1] + (POINTER - P[DATA].start), pointer(), 8);
    if (L.swap_script) mine[0][PLACE + 0x130] ^= 0x55;
    OK(!memcmp(mine[0], P[DEVICE].mem, P[DEVICE].size)); OK(!memcmp(mine[1], P[DATA].mem, P[DATA].size));
    free(mine[0]); free(mine[1]);
    printf("%-26s %4ld reads, %d calls, %d-%d memory, %d writes  %s", what, n, c, made, gone, w, strchr(text, '\n') + 1);
}
#undef NEW
#define NEW(...) unlink(LOG_PATH); srand(5); memset(&L, 0, sizeof(L)); G = (typeof(G)){ .version = "01.00", .runs = 1, .names_in = DEVICE, .script_in = DEVICE, .mode = 2, .closes = 20000, __VA_ARGS__ }
int main(void)
{
    mkdir(DIR_PATH, 0777); setvbuf(stdout, NULL, _IONBF, 0);
    NEW(); load("main menu", 1, IN); SAID("The menu is in."); LOG(", ours"); OK(OURS > 600000); puts(slurp());
    NEW(); L.small = 1; load("in small pieces", 1, IN); SAID("The menu is in.");
    NEW(); L.slow_detach = 1; load("let go only later", 1, IN); SAID("The menu is in.");
    NEW(); L.spoiled = 1; load("first call spoiled", 1, IN); SAID("The menu is in.");
    NEW(); L.far = 2; load("memory too far twice", 1, IN); SAID("The menu is in."); OK(1);
    NEW(); L.far = 9; load("memory always too far", 0, UNTOUCHED); SAID("Nothing was changed");
    NEW(); L.no_memory = 1; load("no memory", 0, UNTOUCHED); SAID("Nothing was changed"); LOG("no memory near the scripts");
    NEW(); L.deaf = 1; load("no answer to calls", 0, UNTOUCHED); SAID("Nothing was changed"); LOG("doesn't answer");
    NEW(); L.no_calls = 1; load("calls not found", 0, UNTOUCHED); SAID("Nothing was changed"); LOG("weren't found");
    NEW(); L.lose_regs = 1; load("registers lost", 0, UNTOUCHED); SAID("Please close Black Ops 3 now");
    NEW(); L.garble_script = 1; load("script arrives damaged", 0, UNTOUCHED); SAID("Nothing was changed"); LOG("didn't arrive");
    NEW(); L.deny = 1; load("list write does nothing", 1, UNTOUCHED); SAID("Nothing was changed");
    NEW(); L.deny = 2; load("list write refused", 1, UNTOUCHED); SAID("Nothing was changed");
    NEW(); L.garble_list = 1; load("list goes wrong once", 2, UNTOUCHED); SAID("Nothing was changed");
    NEW(); L.garble_always = 1; load("list goes wrong twice", 2, ODD); SAID("Please close Black Ops 3 now");
    NEW(); L.no_attach = 1; load("can't be paused", 0, UNTOUCHED); SAID("Nothing was changed"); LOG("it can't be paused, error 1");
    NEW(); L.no_stop = 1; load("doesn't pause", 0, UNTOUCHED); SAID("Nothing was changed"); LOG("the game didn't pause");
    NEW(); L.dies = 1; load("game ends meanwhile", 0, UNTOUCHED); LOG("the game is gone");
    NEW(); L.no_detach = 1; load("can't be let go", 1, IN); SAID("Please close Black Ops 3 now");
    NEW(); L.swap_late = 1; load("list changes at the end", 0, ODD); SAID("Please close Black Ops 3 now");
    NEW(); L.swap_script = 1; load("script changes meanwhile", 0, UNTOUCHED); SAID("changed the script meanwhile");
    NEW(); L.in_already = 1; load("sent twice, name unknown", 0, UNTOUCHED); SAID("already in"); SAID("from the PS5 home screen");
    NEW(.mode = 0); load("Zombies runs", 0, UNTOUCHED); SAID("isn't the main menu");
    NEW(.mode = 1); load("Multiplayer runs", 0, UNTOUCHED); SAID("isn't the main menu");
    NEW(.busy = 100); load("match is loading", 0, UNTOUCHED); SAID("busy or loading");
    NEW(.late = 100); load("gets busy before writing", 0, UNTOUCHED); SAID("busy or loading, so I changed nothing"); LOG("this is the script we know");
    NEW(.no_script = 1); load("script not loaded", 0, UNTOUCHED); SAID("isn't loaded here");
    NEW(.version = "01.33"); load("version 01.33", 0, UNTOUCHED); SAID("only work with version 01.00"); OK(reads == 0);
    NEW(.runs = 0); load("game not running", 0, UNTOUCHED); SAID("isn't running");
    NEW(.no_rights = 1); load("no rights", 0, UNTOUCHED); SAID("didn't get the right");
    /* after it is in: the game gets its own script back */
    NEW(.closes = 0, .match = 40000); load("a match", 2, BACK); SAID("The menu is in."); SAID(DONE); LOG("at 24 of 24 places"); OK(called == 0 || maps_made == 1); OK(T > 40000 + 60000 && T < 40000 + 140000); puts(slurp());
    NEW(.closes = 0, .match = 1500000); load("a match much later", 2, BACK); SAID(DONE);
    NEW(.closes = 0); load("no match for an hour", 2, BACK); SAID("No match was started"); OK(!strstr(said, DONE));
    NEW(.closes = 70000, .match = 40000); load("closed while loading", 1, IN); LOG("the game was closed"); OK(!strstr(said, DONE));
    NEW(.closes = 0, .match = 40000); L.unwritten = 1; load("no sign of loading", 2, BACK); SAID(DONE); LOG("at 0 of 24 places");
    NEW(.closes = 0, .match = 40000, .restless = 1); load("never calm", 1, IN); SAID(NOT);
    NEW(.closes = 0, .match = 40000); L.deny_back = 1; load("can't be given back", 2, IN); SAID(NOT);
    NEW(.closes = 0, .match = 40000); L.other_menu = 1; load("someone else changed it", 1, ODD); SAID(NOT); LOG("isn't as we left it");
    NEW(.closes = 0, .match = 1); load("sent during a match", 0, UNTOUCHED); SAID("busy or loading");
    NEW(.closes = 0, .match = -100000); load("sent in a calm match", 0, UNTOUCHED); SAID("This looks like a match");
    /* sent a second time, before and during the match: the new one goes on watching */
    for (int late = 0; late < 2; late++) {
        NEW(.closes = 20000); run(); OK(leads_to() == room_at); strcpy((char *)P[DEVICE].mem + PLACE - 40, T7_SCRIPT);
        put_raw(3, P[DEVICE].start + PLACE - 40, SCRIPT_SIZE, room_at);
        G.closes = 0; G.match = late ? 1 : 40000; T = late ? 70000 : 0; said[0] = 0; calls = 0; list_writes = 1; g_game = NULL; g_reads = g_refused = 0; memset(&g_swap, 0, sizeof(g_swap));
        check_main();
        SAID("already in"); SAID(DONE); OK(list_writes == 2 && wrong == 0 && risky == 0 && outside == 0 && leads_to() == P[DEVICE].start + PLACE);
        printf("sent twice, %s\n", late ? "in the match" : "at the menu");
    }
    int checked = 0;                            /* one bit off anywhere that matters: never written */
    static const int at[] = { 0x07, 0x08, 0x20, 0x3a, 0x3c, 0x44, 0xdd, 0xec, 0xee, 0x112, 0x138, 0x148, 0x16b, 0x178, 0x17a, 0x180, 0x188, 0x18c, 0x18d, 0x194, 0x19c, 0x1a0, 0x1a1, 0x1ac, 0x1b0, 0x1bc, 0x1c0, 0x1c4, 0x1c8, 0x1cc };
    for (size_t i = 0; i < sizeof(at) / sizeof(at[0]); i++) { NEW(); L.flag = at[i]; run(); OK(!called && !list_writes); if (!list_writes) checked++; SAID("I changed nothing"); }
    printf("%d of %d changed scripts left alone\n", checked, (int)(sizeof(at) / sizeof(at[0])));
    printf(bad ? "%d FAILED\n" : "all good\n", bad); return bad != 0;
}
