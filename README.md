<h1 align="center">Black Ops III Zombies Mod Menu for PS5 (BO3)</h1>

<p align="center">A <strong>Black Ops III Zombies</strong> mod menu for jailbroken <strong>PS5</strong> consoles. Send one file from your PC at the main menu, start a match, open the menu.</p>

<p align="center">
  <a href="https://github.com/XyraL/XS-BO3-Zombies-PS5/releases"><img src="https://img.shields.io/github/v/release/XyraL/XS-BO3-Zombies-PS5?include_prereleases&style=flat-square&color=ff3b3b&label=release" alt="Latest release"></a>
  <img src="https://img.shields.io/badge/PS5%20firmware-14.40-55dcff?style=flat-square" alt="PS5 firmware 14.40">
  <img src="https://img.shields.io/badge/BO3-CUSA02290%20%7C%2001.00-ff9340?style=flat-square" alt="Black Ops III CUSA02290 version 01.00">
  <img src="https://img.shields.io/badge/mode-Zombies%20only-30d158?style=flat-square" alt="Zombies only">
  <a href="https://discord.gg/XRURAw4TM2"><img src="https://img.shields.io/badge/support-discord-5865F2?style=flat-square" alt="Support on Discord"></a>
</p>

<p align="center">
  <a href="https://github.com/XyraL/XS-BO3-Zombies-PS5/releases">Download</a> &nbsp;·&nbsp;
  <a href="https://xyralscripts.dev/xs-bo3-zombies-ps5">Website</a> &nbsp;·&nbsp;
  <a href="#how-to-inject-it">How to inject it</a> &nbsp;·&nbsp;
  <a href="#controls">Controls</a> &nbsp;·&nbsp;
  <a href="#problems">Problems</a> &nbsp;·&nbsp;
  <a href="https://discord.gg/XRURAw4TM2">Discord</a>
</p>

---

Apparition by CF4_99, running in the PS4 version of Black Ops III on a jailbroken PS5.

> [!WARNING]
> **Offline and solo only.** Stay signed out of PSN. Modding online can get your account or console banned.

## What it supports

| | |
|---|---|
| **PS5 firmware** | 14.40. Others are untested |
| **Game** | Call of Duty: Black Ops III (PS4), `CUSA02290` |
| **Game version** | `01.00` only |
| **Mode** | Zombies |

To check your version, highlight the game, press **Options** and choose **Information**. Not every map has been tested.

## How to inject it

You need a jailbroken PS5 with an ELF loader on port `9021`, and a PC on the same network.

1. Download `xyral-bo3-zm-v0.1.elf` from [Releases](https://github.com/XyraL/XS-BO3-Zombies-PS5/releases).
2. Open Black Ops III and wait about a minute at the **main menu**.
3. Send the file **once** to your PS5's IP address, port `9021`, with [XyraL Toolbox](https://github.com/XyraL/XS-Toolbox/releases) or NetCat GUI.
4. Wait for **"The menu is in. Start a solo Zombies match."**
5. Start a solo Zombies match and press **L2 + R3**.

**Before you leave a match**, wait for **"All set. You can leave this match when you want."** Leaving earlier can crash the game. If you see **"I couldn't make leaving the match safe"**, close the game from the PS5 home screen.

Send the file again at the main menu before every match. Restart Game removes the menu too.

## Controls

| Button | |
|---|---|
| L2 + R3 | Open |
| L2 + L1 | Quick menu |
| D-pad | Move, change a value |
| Square | Select |
| R3 | Back or close |

Change the buttons under **Menu Customization > Open Controls**.

## What's in the menu

| | |
|---|---|
| **Basic Scripts** | God mode, no clip, unlimited ammo, score, perks, speed, third person, invisibility |
| **Weaponry** | Weapons, attachments, camos, equipment, Pack-a-Punch, saved loadouts |
| **Bullet Menu, Aimbot** | Projectiles, equipment and effects as bullets |
| **Power-Ups, Teleports, Fun Scripts** | Force field, jetpack, moon gravity, forge mode |
| **Advanced Scripts** | AC-130, artillery strike, UFO, sentry, body guard |
| **Forge, Entities, Spawnables** | Place, rotate and scale models, skybase, drop tower, merry-go-round |
| **Zombie Options** | Spawner, health, movement, animations, model, teleport |
| **Server Modifications** | Round, doors, mystery box, craftables, time scale, map |
| **Map scripts** | Extra options for many maps |
| **Game Modes** | All The Weapons, Sharpshooter, Mod Menu Lobby |
| **Profile Management** | Rank, prestige, challenges, weapon ranks, achievements |
| **Menu Customization** | Colors, size, position, buttons, designs |

> [!CAUTION]
> **Profile Management** changes your own stats and trophies, and that may be permanent.

## Problems

| What you see | Fix |
|---|---|
| Can't connect | Check the IP address and that your ELF loader is running on port 9021 |
| "Black Ops 3 isn't running" | Open the game, wait at the main menu, then send it again |
| "The game is busy or loading" | Wait until nothing is loading, then send it again |
| "I only work with version 01.00" | Your game version isn't supported |
| "This looks like a match" | Go to the main menu. Already there? Restart the game |
| "The PS5 didn't let me put the menu in" | Restart the PS5, jailbreak again and retry |
| "Something went wrong. Please close Black Ops 3 now." | Close the game from the PS5 home screen first |

Crashes and anything else: [open an issue](https://github.com/XyraL/XS-BO3-Zombies-PS5/issues) with the map, the option and the `bo3-loader` log from `/data/xyralscripts/`.

## Build

See [BUILDING.md](docs/BUILDING.md) and [HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md).

## Credits

Original menu: [Apparition](https://github.com/CF4x99/Apparition) by CF4_99. Script compiler: [Loadstone](https://github.com/Tazhys/loadstone) by Tazhys. Everything else is in [NOTICE.md](NOTICE.md).

The loader and tools are [GPL-3.0](LICENSE). The menu script belongs to its author. Not affiliated with Activision, Treyarch or Sony.
