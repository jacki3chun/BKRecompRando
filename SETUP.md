# BKRecompRando setup guide

## What you need

- **Banjo-Kazooie: Recompiled** 1.0.1 or later, from [BanjoRecomp/BanjoRecomp releases](https://github.com/BanjoRecomp/BanjoRecomp/releases). It needs your own Banjo-Kazooie (USA 1.0) ROM: follow the port's own instructions to set it up and check the game runs.
- **Archipelago** 0.6 or later, from [ArchipelagoMW/Archipelago releases](https://github.com/ArchipelagoMW/Archipelago/releases), to generate and host seeds.
- The files from the [latest BKRecompRando release](https://github.com/jacki3chun/BKRecompRando/releases): `bk_recomp_rando.nrm`, `APCpp-Glue.dll`, `bk_tracker.html`, `bk_tracker_compact.html`, `banjo_kazooie.apworld` and `Banjo-Kazooie.yaml`.

## 1. Install the mod

1. Open the game's `mods` folder: in the game, open Mods and choose the button that opens the mods folder (or create a `mods` folder next to the game's executable).
2. Put `bk_recomp_rando.nrm` **and** `APCpp-Glue.dll` in it. The mod doesn't load without the DLL.
3. Put `bk_tracker.html` and `bk_tracker_compact.html` in it too. They're the web tracker, which opens in your browser when you connect.
4. Restart the game, open **Mods** and enable **BKRecompRando**. Its settings there set the notification corner and duration, and whether the tracker opens on connect.

## 2. Install the apworld

1. Put `banjo_kazooie.apworld` in Archipelago's `custom_worlds` folder (or double-click it, which installs it with the Archipelago Launcher).
2. Restart the Archipelago Launcher if it was open.

## 3. Make your options file

1. Copy `Banjo-Kazooie.yaml` and set `name:` to your slot name.
2. Change the options you want. Each option is described in the file. The main ones:
   - Goal: `goal_defeat_gruntilda`, `goal_jiggies`, `goal_notes`, `goal_jinjos` (all enabled requirements must be met).
   - `randomize_moves`, `starting_moves`, `notesanity`.
   - `level_unlock_mode`, `note_door_cost_percent`, `level_unlock_cost_percent`.
   - `death_link`.

## 4. Generate and host

1. Put every player's YAML in Archipelago's `Players` folder and run **Generate** from the Launcher. The seed is written to the `output` folder.
2. Host it: upload the seed's zip to [archipelago.gg](https://archipelago.gg/uploads), or run **Host** from the Launcher to host it on your machine.

## 5. Play

1. Start the game. The connection screen asks for the server address (for example `archipelago.gg:38281`, or `localhost:38281` for a local host), your slot name and the password, if any.
2. Pick an empty file for a new seed. Each slot and seed has its own save, so your normal saves are untouched, and you can stop and continue later.
3. Items you receive and checks you send show as notifications. If you play offline, checks are sent the next time you load that file while connected.

## Troubleshooting

- **The mod doesn't appear in Mods:** check both files are in the `mods` folder and the game is 1.0.1 or later.
- **"Failed to load mod library: APCpp-Glue.dll":** use the DLL from v0.1.0-rc3 or later. Older ones needed the Microsoft Visual C++ Redistributable (x64); installing it also fixes them.
- **It won't connect:** check the address and port, and that the slot name matches your YAML exactly (it's case sensitive).
- **The generator says Banjo-Kazooie is already registered:** remove other copies of the apworld from `custom_worlds` and `lib/worlds`.

More about the mod (what works, location IDs, building from source): see `README.md` or https://github.com/jacki3chun/BKRecompRando.
