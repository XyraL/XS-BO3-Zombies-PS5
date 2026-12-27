/* The console's debugger call, as in the SDK. test/load.c answers it. */
#pragma once
#include <stddef.h>
#define PT_STEP 9
#define PT_ATTACH 10
#define PT_DETACH 11
#define PT_IO 12
#define PT_GETREGS 33
#define PT_SETREGS 34
#define PIOD_READ_D 1
#define PIOD_WRITE_D 2
struct ptrace_io_desc { int piod_op; void *piod_offs, *piod_addr; size_t piod_len; };
