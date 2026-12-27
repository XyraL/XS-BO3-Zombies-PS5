#!/usr/bin/env bash
# Runs the check and the loader against a pretend game on this PC. Needs clang-18.
# Usage: run.sh [compiled menu]
set -euo pipefail
cd "$(dirname "$0")/.."; d="$(mktemp -d)"; trap 'rm -rf "$d"' EXIT
clang-18 -std=gnu11 -Wall -Wextra -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined ${FLAGS:-} -Itest/fake -DDIR_PATH="\"$d\"" -DAPPMETA="\"$d/appmeta\"" -o "$d/run" test/run.c src/check.c
if [ -n "${1:-}" ]; then cp "$1" "$d/script.gscc"; else python3 tools/make_test_script.py "$d/script.gscc"; fi
clang-18 -std=gnu11 -Wall -Wextra -Wno-initializer-overrides -Wno-unused-function -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined ${FLAGS:-} -DLOADER -DIN_MATCH=150 -Itest/fake -DDIR_PATH="\"$d/l\"" -DAPPMETA="\"$d/appmeta-l\"" -o "$d/load" test/run.c src/check.c src/known_script.c src/script.S -I"$d"
r=0
mkdir -p "$d/l"
ASAN_OPTIONS=detect_leaks=0 "$d/load" > "$d/load.txt" 2>&1 & other=$!
ASAN_OPTIONS=detect_leaks=0 "$d/run" || r=1
wait $other || r=1
echo "--- loader"; cat "$d/load.txt"
exit $r
