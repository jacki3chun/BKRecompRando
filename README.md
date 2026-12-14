# BKRecompRando

An [Archipelago](https://archipelago.gg) multiworld mod for [Banjo-Kazooie: Recompiled](https://github.com/BanjoRecomp/BanjoRecomp), built from [BKRecompModTemplate](https://github.com/BanjoRecomp/BKRecompModTemplate). It pairs with the Banjo-Kazooie apworld from [jacki3chun/Archipelago-BK](https://github.com/jacki3chun/Archipelago-BK/tree/gigarewrite) (branch `gigarewrite`, a fork of [RecompRando/Archipelago-BK](https://github.com/RecompRando/Archipelago-BK)).

**Status: release candidate.** Requires Banjo-Kazooie: Recompiled 1.0.1 or later (1.0.0 never runs mod UI callbacks); tested on 1.0.2 for Windows.

## AI disclosure

This mod is made with generative AI. Most of its code and documentation was written by Claude, an AI model made by Anthropic, under the maintainer's direction, and is tested by playing it. The same applies to our changes in the companion forks: the apworld ([jacki3chun/Archipelago-BK](https://github.com/jacki3chun/Archipelago-BK/tree/gigarewrite)), the glue library ([jacki3chun/RecompRandoGlue](https://github.com/jacki3chun/RecompRandoGlue/tree/bk-randomizer)) and APCpp ([jacki3chun/APCpp](https://github.com/jacki3chun/APCpp/tree/scout-slot-locations)). Commits written with AI carry a `Co-Authored-By: Claude` line.

This is an independent project. It is not affiliated with or endorsed by the Banjo: Recompiled, N64 Recompiled or RecompRando teams. Several of those projects don't accept AI-generated contributions (see the `CONTRIBUTING.md` of [Banjo: Recompiled](https://github.com/BanjoRecomp/BanjoRecomp/blob/main/CONTRIBUTING.md) and [MMRecompRando](https://github.com/RecompRando/MMRecompRando/blob/main/CONTRIBUTING.md)), and we respect that:

- We don't intend to merge any of our code into the original projects, and we won't open pull requests to them.
- Please don't report problems with this mod to those teams. Open an issue [here](https://github.com/jacki3chun/BKRecompRando/issues) instead.

## Setup guide

See [SETUP.md](SETUP.md): installing the port and the mod, making your options file, generating and connecting.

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
