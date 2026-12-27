#pragma once
#include <stddef.h>
#define CTL_KERN 1
#define KERN_PROC 14
#define KERN_PROC_PROC 8
#define KERN_PROC_VMMAP 32
int sysctl(const int *mib, unsigned n, void *out, size_t *size, const void *in, size_t in_size);
