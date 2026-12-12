# Roadmap: seeds that never lock you out

Today the apworld generates checks and items the mod doesn't handle yet. The generator then puts
real items (Jiggies, moves, world unlocks) on checks the game never sends, and its logic counts on
items the game never applies (cauldron warps, seasons, transformations). Any seed can get stuck.

The goal: every location the apworld can create is sent by the mod, and every item it can place
does something in the game. Until each kind is done, the apworld must leave it out (phase 0).

## Status

All four phases are done (uncommitted, not yet tested in game). Every location kind the apworld
can create is sent by the mod, and every item it can place is applied; the apworld's support
lists now cover all of them. Checked: 48 seeds per phase over 4 option combos plus 12 with every
option on, and in each one every location is one the mod sends and every item one it applies.

## Phases

### Phase 0: safety net (done, uncommitted)

What was done:
- The apworld only creates the location kinds the mod sends and the items it applies.
- Mumbo's transformations and CCW's seasons are base game events (Mumbo transforms Banjo, the
  season switches open the seasons) instead of items, so the logic still uses them.
- Mod: refills (eggs, red / gold feathers, health, extra life) now add what they say.
- Mod: Mumbo checks the Mumbo Tokens but doesn't take them. The logic counts each transformation
  at its own price, so only 25 Tokens (the Bee's price) are progression; the other 91 are filler.
- Level unlock order: each next world is one whose entrance (behind its note door) can be reached
  with the worlds already open. A random order could put every early world behind doors the
  available Notes can't open.
- Notes (notesanity) and Jiggies are placed first, in this world, with retries: nearly all of
  them are needed and the main fill had too few early checks for them.
- The Notes goal is capped at 882 (the last door's base cost).

Checked: 84 seeds over 7 option combos and 3 two-player seeds generate, and in every one each
location is one the mod sends and each item one it applies.

Known: notesanity with full door costs fails to generate about 1 seed in 6 (the generator says so
and a new seed is rolled). Phase 1 brings back early Lair checks, which gives the fill room.

Original plan:

Make the apworld create only what the mod handles, so every seed is playable while the rest is built.

1. In the apworld, keep a list of supported location kinds (by ID top byte) and item kinds.
2. Skip unsupported locations and items when creating them; filler fills the gap.
3. Rules that *require* a removed item fall back to the base game's way: for example CCW's
   seasons through their switches (`can_reach_ccw_*_switch`), Mumbo's transformations through
   tokens alone, cauldrons through walking.
4. Generate many seeds (different options and seeds) and check that each location kind used is
   one the mod sends. The generator itself rejects seeds with unreachable checks, which shows any
   rule still pointing at a removed item.
5. Each later phase moves its kinds onto the supported list.

### Phase 1: the Lair (done, uncommitted, not yet tested in game)

What was done:
- Extra Lives, all 54 (not only the Lair's): IDs are 0x0D, the map, and x + y + z of the setup
  position, checked against every Extra Life in the ROM's setup files. Numbered exceptions: MM's
  fifth hut, RBB's container, Mr. Vile's three, Furnace Fun's three. The life itself is only held
  back when the location is in the seed.
- Brentilda: her fact text is 0x1080 + n*3 + fact; the check is 0x19 | n << 4 | fact (all ten
  Brentildas' numbers checked against the setup files).
- Warp cauldrons: items activate a colour's pair and check both activations; a cauldron can't be
  activated without its item; warping is a check per cauldron.
- Water switches, Cheato's spells: checks from their flags. Double Health: finishing the puzzle is
  a check, the Double Health item gives it.
- With these back in the seeds, notesanity generates again (24 of 24).

Original plan:

- Brentilda facts (30): hook the Brentilda dialog; send fact 1/2/3 as each is heard.
- Warp cauldrons: send activations and warps as checks; apply cauldron items by setting the pair's
  activation flags. Decide what activating a cauldron in game does when its item isn't received.
- GL water switches (3), Cheato spells (3), Double Health puzzle (location + item).
- Extra Lives in the Lair and Spiral Mountain (part of the 54).

### Phase 2: Mumbo transformations (done, uncommitted, not yet tested in game)

What was done:
- Transformations are items. Mumbo transforms Banjo only once the item is received (the mod marks
  it paid); without it he says which item he needs.
- Having enough Mumbo Tokens for a transformation at Mumbo is its check (0x0D000001..5). He still
  doesn't take the Tokens.
- Not done: an option for custom Token costs.

Original plan:

- Items: a transformation is usable only once received; Mumbo refuses it otherwise.
- Option: token costs per transformation (base game 5/10/15/20/25), with logic to match.
- Locations: "Mumbo's Transformation (…)" checks when Mumbo first transforms Banjo.

### Phase 3: world collectibles and switches (done, uncommitted, not yet tested in game)

What was done:
- Witch switches and GV's SNS switch: checks from their flags.
- Chimpy's orange, Blubber's gold, FP's presents: picking each up is its check (the level
  collectible's collision). The gold bars' IDs are 0x0C and x + y + z of the setup position.
- Caterpillars: 0x13, the map, and x + y + z of where each was first seen (its setup position),
  all 21 checked against the ROM. Acorns: by map and setup position.
- Mr. Vile's holes: eating a Yumblie or Grumblie there; 0x1B | x << 12 | z of the Yumblie's setup
  position, all 25 checked against the ROM.
- CCW's seasons are items: a season's door opens only once its item is received (right away if
  Banjo is in the hub). Pressing a season switch is a check.

Original plan:

- Extra Lives in the worlds (rest of the 54): pickup hook, IDs from position (as Notes).
- Witch switches (9), GV SNS switch, Chimpy's orange, Blubber's Gold, FP presents.
- CCW: season switches and season items (season doors open only when received), caterpillars,
  acorns; BGS Mr. Vile holes.

### Phase 4: Stop 'n' Swop and filler (done, uncommitted, not yet tested in game)

What was done:
- The eggs' and Ice Key's states are global save data in the base game (shared by all files).
  While connected, the mod answers from the multiworld: unlocked once the unlock item is
  received (this also raises Sharkfood Island for the Pink egg), collected once its location is
  checked. Collecting one is its check.
- Furnace Fun tiles: clearing a tile (right answer, Joker Card, or a failed special tile) is its
  check; the IDs are the tiles' quiz flags, 401..495.

Original plan:

- Secret Eggs and the Ice Key: collecting each is a check; unlock items make them collectable.
- Refills do what they say (add eggs, feathers, a life).
- Furnace Fun tiles (only with furnace_fun_sanity).

## How each phase is checked

- Generate seeds with the kinds added and confirm every new location is sent: a script that reads
  the seed's locations and checks each kind against the mod's list.
- A test seed with plando-like server sends (`/send`, `/send_location`) to try each new item and
  check in game, the way Jinjosanity was tested.
- The web tracker's table should show the new kinds per world as they're added.
