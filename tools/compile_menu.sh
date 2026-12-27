#!/usr/bin/env bash
# compile_menu.sh <t7c> <out.gscc> : joins, compiles and checks the menu.
set -uo pipefail
cd "$(dirname "$0")/.."; d="$(mktemp -d)"; trap 'rm -rf "$d"' EXIT
python3 tools/build_menu.py menu "$d/menu.gsc" || exit 1
if ! m="$("$1" "$d/menu.gsc" "$2" 2>&1)"; then
    echo "$m"; n="$(echo "$m" | grep -oE 'duplicaterender_mgr.gsc:[0-9]+' | head -1 | cut -d: -f2)"
    [ -z "$n" ] || { awk -v n="$n" '$1<=n {l=$1; f=$2} END {print f ":" n-l+1}' "$d/menu.gsc.lines"; sed -n "${n}p" "$d/menu.gsc"; }
    exit 1
fi
echo "$m"; python3 tools/check_script.py "$2" "$d/menu.gsc" && python3 tools/check_stack.py "$2"
