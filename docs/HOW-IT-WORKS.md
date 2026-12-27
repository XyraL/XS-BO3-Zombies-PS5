# How it works

At the main menu Black Ops III has 115 scripts loaded. One of them, `duplicaterender_mgr.gsc`, only registers itself. The loader puts the menu in its place:

1. It checks the title ID and version, and that the main menu is open and calm.
2. It reads the game's list of scripts. Every read first has to pass `not_safe` in `src/check.c`: only ordinary memory from the system's own memory map, never graphics memory, devices or unlisted places.
3. It goes on only when the script it wants to replace is exactly the known one.
4. It pauses the game as its debugger, gets memory from it, writes the menu there and reads it back. Only then it changes one pointer in the list.
5. It stays in the background. Once a match has loaded the menu, it makes the pointer lead to the game's own script again, because the main menu, Multiplayer and Campaign can't load a Zombies script. The menu that is running keeps running.

The game's own script and code are never changed, and closing the game undoes everything.

A match is told from the main menu by the size of the memory map: about 9,300 pieces at the menu and 36,000 or more in a match.

## What is known about version 01.00

- Script version is 0x1b (01.33 has 0x1c). Header, tables and alignment are the same.
- The opcode numbers are the console numbers of 0x1c, as listed in [atian-cod-tools](https://github.com/ate47/atian-cod-tools). `character.gsc` (458 instructions) decodes with them from start to end without an unknown code. The PC table for 0x1b does not fit.
- At the main menu 115 scripts are loaded, `duplicaterender_mgr.gsc` among them (464 bytes).

## What was changed in the menu

- Functions that version 01.00 doesn't have are replaced, see `menu/xs.gsc`.
- The damage hooks are only set when an option needs them. With them always on, the game crashed when aiming and shooting.
- The list changes without fades, and the look is in `XyraLHud` in `menu/Menu/designHud.gsc`.
