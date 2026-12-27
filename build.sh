#!/usr/bin/env bash
# Builds the BO3 check and the loader. Usage: build.sh <output folder> [compiled menu]
# Without a menu the loader gets the test script.
set -euo pipefail
cd "$(dirname "$0")"
sdk="${PS5_PAYLOAD_SDK:-/opt/ps5-payload-sdk}"; out="${1:-.}"
"$sdk/bin/prospero-clang" -std=gnu11 -Wall -Wextra -Wshadow -Werror -O2 -o "$out/bo3-check.elf" src/main.c src/check.c src/read.c -lSceNotification
# "It only reads": our own code must not even ask for anything that can change a game, or walk
# the system's lists of it. Only read.c may make the system call, and only to read.
for f in main check read; do "$sdk/bin/prospero-clang" -std=gnu11 -O2 -c -o "/tmp/bo3-$f.o" "src/$f.c"; done
bad="copyin|copyout|ptrace|mprotect|vmem|setlong|setint|dynlib|kill"
if "$sdk/bin/llvm-nm" -u /tmp/bo3-main.o /tmp/bo3-check.o /tmp/bo3-read.o | grep -E "$bad" ||
   "$sdk/bin/llvm-nm" -u /tmp/bo3-main.o /tmp/bo3-check.o | grep -w syscall ||
   [ "$(grep -c "syscall(" src/read.c)" != 1 ] || grep -q 0x13 src/read.c; then echo "this can do more than read"; exit 1; fi
if [ -n "${2:-}" ]; then python3 tools/check_script.py "$2"; cp "$2" "$out/script.gscc"; else python3 tools/make_test_script.py "$out/script.gscc"; fi
"$sdk/bin/prospero-clang" -std=gnu11 -Wall -Wextra -Wshadow -Werror -O2 -DLOADER -o "$out/bo3-loader.elf" src/main.c src/check.c src/read.c src/known_script.c src/write.c src/script.S -Wa,-I"$out" -lSceNotification
# The loader may change the game too, but only through write.c, and only from put_script and give_back.
"$sdk/bin/prospero-clang" -std=gnu11 -O2 -DLOADER -c -o /tmp/bo3-lmain.o src/main.c
"$sdk/bin/prospero-clang" -std=gnu11 -O2 -c -o /tmp/bo3-script.o src/known_script.c
if "$sdk/bin/llvm-nm" -u /tmp/bo3-lmain.o /tmp/bo3-script.o | grep -E "$bad" || "$sdk/bin/llvm-nm" -u /tmp/bo3-lmain.o /tmp/bo3-script.o | grep -w syscall ||
   [ "$(grep -c "place_script(" src/main.c)" != 1 ] || [ "$(grep -c "lead_back(" src/main.c)" != 1 ] || [ "$(grep -c "syscall(" src/write.c)" != 1 ] ||
   [ "$(grep -oE "PT_[A-Z]+" src/write.c | sort -u | tr "\n" " ")" != "PT_ATTACH PT_DETACH PT_GETREGS PT_IO PT_SETREGS PT_STEP " ]; then echo "the loader can do more than it should"; exit 1; fi
"$sdk/bin/prospero-strip" "$out/bo3-check.elf" "$out/bo3-loader.elf"
echo "built bo3-loader.elf, $(stat -c%s "$out/bo3-loader.elf") bytes, with a script of $(stat -c%s "$out/script.gscc")"
echo "built bo3-check.elf, $(stat -c%s "$out/bo3-check.elf") bytes, only reads"
