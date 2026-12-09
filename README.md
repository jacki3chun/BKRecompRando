# BKRecompRando

An [Archipelago](https://archipelago.gg) multiworld mod for [Banjo-Kazooie: Recompiled](https://github.com/BanjoRecomp/BanjoRecomp), built from [BKRecompModTemplate](https://github.com/BanjoRecomp/BKRecompModTemplate). It pairs with the Banjo-Kazooie apworld from [jacki3chun/Archipelago-BK](https://github.com/jacki3chun/Archipelago-BK/tree/gigarewrite) (branch `gigarewrite`, a fork of [RecompRando/Archipelago-BK](https://github.com/RecompRando/Archipelago-BK)).

**Status: release candidate.** Requires Banjo-Kazooie: Recompiled 1.0.1 or later (1.0.0 never runs mod UI callbacks); tested on 1.0.2 for Windows.

## Setup guide

### What you need

- **Banjo-Kazooie: Recompiled** 1.0.1 or later, from [BanjoRecomp/BanjoRecomp releases](https://github.com/BanjoRecomp/BanjoRecomp/releases). It needs your own Banjo-Kazooie (USA 1.0) ROM: follow the port's own instructions to set it up and check the game runs.
- **Archipelago** 0.6 or later, from [ArchipelagoMW/Archipelago releases](https://github.com/ArchipelagoMW/Archipelago/releases), to generate and host seeds.
- The files from the [latest BKRecompRando release](https://github.com/jacki3chun/BKRecompRando/releases): `bk_recomp_rando.nrm`, `APCpp-Glue.dll`, `banjo_kazooie.apworld` and `Banjo-Kazooie.yaml`.

### 1. Install the mod

1. Open the game's `mods` folder: in the game, open Mods and choose the button that opens the mods folder (or create a `mods` folder next to the game's executable).
2. Put `bk_recomp_rando.nrm` **and** `APCpp-Glue.dll` in it. The mod doesn't load without the DLL.
3. Restart the game, open **Mods** and enable **BKRecompRando**. Its settings there set the notification corner and duration.

### 2. Install the apworld

1. Put `banjo_kazooie.apworld` in Archipelago's `custom_worlds` folder (or double-click it, which installs it with the Archipelago Launcher).
2. Restart the Archipelago Launcher if it was open.

### 3. Make your options file

1. Copy `Banjo-Kazooie.yaml` and set `name:` to your slot name.
2. Change the options you want. Each option is described in the file. The main ones:
   - Goal: `goal_defeat_gruntilda`, `goal_jiggies`, `goal_notes`, `goal_jinjos` (all enabled requirements must be met).
   - `randomize_moves`, `starting_moves`, `notesanity`.
   - `level_unlock_mode`, `note_door_cost_percent`, `level_unlock_cost_percent`.
   - `death_link`.

### 4. Generate and host

1. Put every player's YAML in Archipelago's `Players` folder and run **Generate** from the Launcher. The seed is written to the `output` folder.
2. Host it: upload the seed's zip to [archipelago.gg](https://archipelago.gg/uploads), or run **Host** from the Launcher to host it on your machine.

### 5. Play

1. Start the game. The connection screen asks for the server address (for example `archipelago.gg:38281`, or `localhost:38281` for a local host), your slot name and the password, if any.
2. Pick an empty file for a new seed. Each slot and seed has its own save, so your normal saves are untouched, and you can stop and continue later.
3. Items you receive and checks you send show as notifications. If you play offline, checks are sent the next time you load that file while connected.

### Troubleshooting

- **The mod doesn't appear in Mods:** check both files are in the `mods` folder and the game is 1.0.1 or later.
- **It won't connect:** check the address and port, and that the slot name matches your YAML exactly (it's case sensitive).
- **The generator says Banjo-Kazooie is already registered:** remove other copies of the apworld from `custom_worlds` and `lib/worlds`.

## What works

- A connection screen at startup (server, slot, password, or play offline). Each connection uses its own save file, `ap_<slot>_<seed>`, so normal saves are untouched.
- Checks: Jiggies, Mumbo Tokens, Empty Honeycomb Pieces, Jinjos, Notes and Bottles' molehills.
- Resending checks the save already has (collected offline or before a crash) when a file loads, and hidden saved notes when a map loads.
- Notifications in the bottom-left corner for items received, checks found or sent, and a summary of items received while away.
- Jinjosanity (on by default): Jinjos are items; a world's Jinjo Jiggy check is sent once its five Jinjo items arrive.
- Slot options: custom goals (defeat Gruntilda, Jiggies, Notes, Jinjos), moves randomized or vanilla, and Death Link.
- Lair: note doors open at the seed's costs and send checks; worlds open when their Open item arrives (Mumbo's Mountain from the start), with Jiggy thresholds sending the Level Unlock checks; world puzzles are closed.
- Mod settings: notification corner and duration.
- Received items: Jiggies, Mumbo Tokens, Empty Honeycomb Pieces (health upgrades included), Notes (counted for note doors) and moves. Moves not received are locked even if Bottles taught them; molehills always give the short refresher dialog.

Not yet: other items (refills, cauldrons, transformations), "Talon Trot Speed Only", item icons in notifications, Mumbo transformations.

## Location IDs

The top byte is the category; the rest comes from the game (bk-decomp `enums.h`):

| Category | ID |
|---|---|
| Jiggy | `jiggy_id` |
| Note | `0x01`, map, low 16 bits of the note's x + y + z |
| Empty Honeycomb | `0x02000000 \| honeycomb_id` |
| Mumbo Token | `0x03000000 \| token_id` |
| Molehill | `0x04000000 \| ability_id` (the move taught) |
| Jinjo | `0x06`, level, Jinjo marker ID (`0x5A`-`0x5E`) |

## Building

Needs clang 18.1.8 (19.1.0 and the LLVM 23 builds lack a working MIPS target), `make`, and `RecompModTool` from [N64Recomp](https://github.com/N64Recomp/N64Recomp/releases). Run `make`, then `RecompModTool mod.toml build`. On Windows, run `make` from PowerShell or cmd: the Makefile uses cmd syntax.

The mod imports from `APCpp-Glue.dll`, built from [jacki3chun/RecompRandoGlue](https://github.com/jacki3chun/RecompRandoGlue/tree/bk-randomizer) (branch `bk-randomizer`, a fork of [RecompRando/RecompRandoGlue](https://github.com/RecompRando/RecompRandoGlue)); put it next to the `.nrm`. That branch uses [jacki3chun/APCpp](https://github.com/jacki3chun/APCpp/tree/scout-slot-locations) (branch `scout-slot-locations`, LGPL 2.1), with a fix to scout only the locations in the slot's seed (from the `Connected` packet): scouting every location in the data package makes the server reject the request when the apworld leaves locations out.

## Licenses

The mod is CC0 (from the template). `APCpp-Glue.dll` contains APCpp, licensed under the LGPL 2.1; its source, with our change, is at the link above.
