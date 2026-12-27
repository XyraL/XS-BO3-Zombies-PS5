#!/usr/bin/env bash
# Builds t7c in WSL. Usage: build.sh <outdir>
set -euo pipefail
cd "$(dirname "$0")"; o="$1"; mkdir -p "$o/obj"
src="xs_main.cpp t7/t7_compiler.cpp t7/t7_prepass.cpp t6/*.cpp t6/misc/*.cpp utils/*.cpp"
for f in $src; do printf '%s\0' "$f"; done | xargs -0 -P 4 -I{} sh -c 'clang++-18 -c -std=c++20 -O1 -w -I. -include cstring "{}" -o "'"$o"'/obj/$(echo "{}" | tr / _).o"'
clang++-18 "$o"/obj/*.o -o "$o/t7c"; echo "built $o/t7c"
