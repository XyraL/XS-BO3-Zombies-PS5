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

This is Apparition by CF4_99, a PC menu, changed to run in the PS4 version of Black Ops III on a jailbroken PS5. It has a new look, and options that harm other players are gone.

> [!WARNING]
> **Offline and solo only.** Stay signed out of PSN and don't take this into online lobbies. Modding online can get your account or console banned.

> [!NOTE]
> **v0.1 is the first release.** It has run on one PS5, on firmware 14.40, with the whole menu opened and used in a match. Not every map has been tested. Early test versions crashed the game and sometimes the console, so close anything you don't want to lose, and please [report](https://github.com/XyraL/XS-BO3-Zombies-PS5/issues) what doesn't work.

## What it supports

| | Supported | Notes |
|---|---|---|
| **PS5 firmware** | 14.40 | The only firmware it has been tested on. Others are untested. |
| **Game** | Call of Duty: Black Ops III (PS4) | The PS4 version, played on a PS5 |
| **Title ID** | `CUSA02290` | |
| **Game version** | `01.00` only | The loader checks this first and leaves other versions alone |
| **Mode** | Zombies | Not Multiplayer or Campaign |
| **Play** | Offline, solo | |

To check your game version, highlight Black Ops III on the PS5 home screen, press **Options** and choose **Information**.

## What you need

- A jailbroken PS5 with an **ELF loader listening on port 9021**
- Black Ops III `CUSA02290` on version `01.00`
- A PC on the same network as the PS5
- [XyraL Toolbox](https://github.com/XyraL/XS-Toolbox), NetCat GUI, or any other tool that sends a file to an IP address and port

## How to inject it

1. Download `xyral-bo3-zm-v0.1.elf` from [Releases](https://github.com/XyraL/XS-BO3-Zombies-PS5/releases).
2. Jailbreak your PS5 and make sure your ELF loader is running.
3. Open Black Ops III, stay offline, and wait about a minute at the **main menu**.
4. Send the file **once** to your PS5's IP address, port `9021`.
5. Wait for this message on the PS5: **"The menu is in. Start a solo Zombies match."**
6. Start a solo Zombies match. Don't open Multiplayer or Campaign first.
7. In the match, hold **L2** and press **R3** to open the menu.

### Before you leave a match

Wait for **"All set. You can leave this match when you want."** It comes a minute or two after the match has loaded. Until then, going back to the main menu can crash the game. If you see **"I couldn't make leaving the match safe"**, close Black Ops III from the PS5 home screen instead.

**Send the file again at the main menu before every match.** If you use Restart Game, the new round won't have the menu.

Nothing is installed and your game files aren't changed. Closing the game removes everything.

## Controls

| Button | Action |
|---|---|
| **L2 + R3** | Open the menu |
| **L2 + L1** | Open the quick menu |
| **D-pad up / down** | Move |
| **D-pad left / right** | Change a value |
| **Square** | Select |
| **R3** | Back, or close the menu |

These are for the default button layout. You can change the buttons that open the menu under **Menu Customization > Open Controls**.

## What's in the menu

- **Basic Scripts:** god mode, no clip, unlimited ammo, score, perks, movement speed, third person, invisibility
- **Weaponry:** weapons, attachments, camos, equipment, Pack-a-Punch, saved loadouts
- **Bullet Menu and Aimbot:** projectiles, equipment and effects as bullets
- **Power-Ups, Teleports and Fun Scripts:** force field, jetpack, moon gravity, forge mode and more
- **Advanced Scripts:** AC-130, artillery strike, flyable UFO, custom sentry, body guard
- **Forge, Entities and Spawnables:** place, rotate and scale models, skybase, drop tower, merry-go-round
- **Zombie Options:** spawner, health, movement, animations, death effects, model and teleport
- **Server Modifications:** set the round, open all doors, mystery box, craftables, time scale, change map
- **Map scripts:** extra options for many of the maps
- **Game Modes:** All The Weapons, Sharpshooter and Mod Menu Lobby
- **Profile Management:** rank, prestige, challenges, weapon ranks and achievements
- **Menu Customization:** colors, width, position, buttons and other designs

> [!CAUTION]
> **Profile Management changes your own profile and trophies, and that may be permanent.** Leave it alone if you care about your stats.

## Problems

| What you see | What to do |
|---|---|
| Your tool can't connect | Check the IP and that the PC and PS5 are on the same network. Make sure the ELF loader is running and the port is 9021. |
| "Black Ops 3 isn't running" | Open the game, wait at the main menu, then send the file again |
| "The game is busy or loading" | Wait until nothing is loading, then send it again |
| "I only work with version 01.00" | Your game has another version. Nothing was changed. |
| "This looks like a match" | Go to the main menu. If you're there already, close Black Ops III, open it and send the file again. |
| "The PS5 didn't let me put the menu in" | Nothing was changed. Restart the PS5, jailbreak again and retry. |
| "Something went wrong. Please close Black Ops 3 now." | Close the game from the PS5 home screen before you do anything else |
| The game or console crashed | [Open an issue](https://github.com/XyraL/XS-BO3-Zombies-PS5/issues) with the map and the option you used |

The log is in `/data/xyralscripts/`, in a file that starts with `bo3-loader`. Please attach it when you report a problem.

## Building it yourself

The full source is here: the loader in `src/`, the menu in `menu/` and the script compiler in `tools/compiler/`. See [docs/BUILDING.md](docs/BUILDING.md), and [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) for what the loader does.

## Credits

- **[CF4_99](https://github.com/CF4x99/Apparition)** — Apparition, the original menu
- **[Tazhys](https://github.com/Tazhys/loadstone)** — Loadstone, for the script compiler and places in the game
- **[ItsJokerZz](https://github.com/ItsJokerZz/DeadOps)** — DeadOps
- **[TheRealRetro](https://github.com/TheRealRetro/BO2-PS5-Mod-Menu)** — the PS5 port our loaders started from
- **[ate47](https://github.com/ate47/atian-cod-tools)** — atian-cod-tools, for the script format
- **[ps5-payload-dev](https://github.com/ps5-payload-dev/sdk)** — PS5 payload SDK
- **XyraLScripts** — the PS5 loader, support for version 01.00 and this version of the menu

## License

The loader and tools are [GPL-3.0-or-later](LICENSE). The menu script belongs to its original author. See [NOTICE.md](NOTICE.md).

Not affiliated with Activision, Treyarch or Sony. No game files are included. Use it at your own risk.
