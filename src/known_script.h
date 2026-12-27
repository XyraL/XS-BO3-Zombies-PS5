/* The game's script that ours replaces. SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stddef.h>
#include <stdint.h>
#define SCRIPT_SIZE 464                 /* duplicaterender_mgr.gsc in version 01.00 */
/* NULL when these are the bytes we know, else what is different. */
const char *not_known(const uint8_t *script, size_t size);
