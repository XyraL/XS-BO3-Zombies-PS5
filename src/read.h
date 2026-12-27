#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
bool reading_begin(void);
void reading_end(void);
bool mem_read(pid_t pid, uint64_t addr, void *out, size_t len);
