# Building

You need Linux or WSL (Ubuntu 24.04 was used) with `clang-18`, `lld-18` and Python 3.

1. **PS5 payload SDK.** Install [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) to `/opt/ps5-payload-sdk`, or set `PS5_PAYLOAD_SDK` to where it is.
2. **Script compiler:** `bash tools/compiler/build.sh /tmp/t7`
3. **Menu:** `bash tools/compile_menu.sh /tmp/t7/t7c /tmp/menu.gscc`
4. **Loader:** `mkdir -p out && bash build.sh out /tmp/menu.gscc`

`out/bo3-loader.elf` is the file that Releases has as `xyral-bo3-zm-v0.1.elf`. `out/bo3-check.elf` only reads: it writes down which functions the game has.

## Testing on the PC

`bash test/run.sh /tmp/menu.gscc` runs the loader against a pretend game. With `FLAGS=-DNO_GATE` the safety checks are off, and the tests must fail.

## Changing the menu

Edit the files in `menu/` and build again. The build compares every call with `data/functions-0100.json`, the list of functions version 01.00 has, and stops when one is missing. It can't check calls through function pointers, so test on your own console before sharing a build.

`python3 tools/crash_log.py ps5-log.txt bo3-loader-v9.log menu.gscc` helps to find where a crash happened. A PS5 system log can hold private details, so don't post it.
