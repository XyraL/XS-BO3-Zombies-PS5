/* The script the loader puts in, built into it. SPDX-License-Identifier: GPL-3.0-or-later */
    .section .rodata.our_script, "a"
    .p2align 4
    .globl our_script, our_script_end
our_script:
    .incbin "script.gscc"
our_script_end:
