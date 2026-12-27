/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

/* CHANGED: the list points to our script. SAME: it still points to the game's own. UNSURE:
   neither is certain, or the game couldn't be let go. */
typedef enum { CHANGED, SAME, UNSURE } swap_result;

/* Pauses the game, gets a piece of memory from it within 2 GB of `old`, puts the script there and
   makes the pointer at `pointer_at` lead to it instead of to `old`. Then the game goes on. Call it
   without the right to read (reading_end). */
swap_result place_script(pid_t pid, uint64_t pointer_at, uint64_t old, const uint8_t *script, size_t len, uint64_t *where, void (*say)(const char *));
/* Makes the pointer lead from `from` back to `to`. Only these 8 bytes are written, and only when it
   still leads to `from`. */
swap_result lead_back(pid_t pid, uint64_t pointer_at, uint64_t from, uint64_t to, void (*say)(const char *));
