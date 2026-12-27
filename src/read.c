/* Reading from another process, with as little effect on the system as possible. The SDK's
 * mdbg_copyout does the same system call, but changes this process's rights before and after
 * every single read. Here that happens once before and once after everything.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <string.h>
#include <unistd.h>
#include <ps5/kernel.h>
#include "read.h"

#define AUTHID_COREDUMP 0x4800000000000006ull
#define SYS_MDBG_CALL 573          /* the same number as in the SDK */
#define OP_READ 0x12

static uint64_t g_authid;
static uint8_t g_caps[16];

bool reading_begin(void)
{
    uint8_t all[16];
    const pid_t self = getpid();
    memset(all, 0xff, sizeof(all));
    g_authid = kernel_get_ucred_authid(self);
    return g_authid && kernel_get_ucred_caps(self, g_caps) == 0 && kernel_set_ucred_authid(self, AUTHID_COREDUMP) == 0 &&
           kernel_set_ucred_caps(self, all) == 0;
}

void reading_end(void)
{
    const pid_t self = getpid();
    if (!g_authid) return;
    kernel_set_ucred_authid(self, g_authid);
    kernel_set_ucred_caps(self, g_caps);
    g_authid = 0;
}

bool mem_read(pid_t pid, uint64_t addr, void *out, size_t len)
{
    struct { uint64_t type, cmd; } cmd = { 1, OP_READ };
    struct { int32_t pid; uint64_t src, dst, len; } args = { pid, addr, (uint64_t)(uintptr_t)out, len };
    struct { int32_t status; uint64_t len; } res;
    do {
        memset(&res, 0, sizeof(res));
        if (syscall(SYS_MDBG_CALL, &cmd, &args, &res) == -1) return false;
        if (res.len > args.len) return false;
        args.src += res.len; args.dst += res.len; args.len -= res.len;
    } while (res.status != 0 && args.len && res.len);
    return true;
}
