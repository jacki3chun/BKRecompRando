// Checks found by doing something rather than collecting a counted item: Extra Lives, Brentilda's
// facts and warping with a cauldron. (Cauldron activations, water switches, Cheato and the
// Double Health puzzle are in lair.c.)
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

// ---- Extra Lives ----
//
// Location IDs are 0x0D, the map, and the low 16 bits of x + y + z of the Extra Life's position in
// the map's setup file (the same scheme as Notes; checked against every Extra Life in the US 1.0
// setup files). A few Extra Lives are numbered instead: those that appear from something (a hut,
// a container, Mr. Vile's game) and Furnace Fun's, two of which have the same position sum.

#define AP_LOC_EXTRA_LIFE(map, low16) (0x0D000000u | (((u32)(map) & 0xFF) << 16) | (u32)(u16)(low16))

static u32 extra_life_location(s16 position[3]) {
    s32 map = map_get();
    s32 sum = position[0] + position[1] + position[2];
    s32 i;

    switch (map) {
        case MAP_2_MM_MUMBOS_MOUNTAIN:
            // Ticker's Tower's is in the setup file; the other appears from the fifth hut.
            return AP_LOC_EXTRA_LIFE(map, ((u16)sum == 0x0D4C) ? 1 : 2);
        case MAP_8E_GL_FURNACE_FUN:
            // At x -1500, 1000 and 1750.
            return AP_LOC_EXTRA_LIFE(map, position[0] < 0 ? 1 : (position[0] < 1400 ? 2 : 3));
        case MAP_38_RBB_CONTAINER_3:
            return AP_LOC_EXTRA_LIFE(map, 1);
        case MAP_10_BGS_MR_VILE:
            // Mr. Vile's second game gives three, one after the other.
            for (i = 1; i <= 3; i++) {
                if (!rando_location_is_checked(AP_LOC_EXTRA_LIFE(map, i))) {
                    return AP_LOC_EXTRA_LIFE(map, i);
                }
            }
            return AP_LOC_EXTRA_LIFE(map, 3);
        default:
            return AP_LOC_EXTRA_LIFE(map, sum);
    }
}

// Called with the Extra Life's position when Banjo touches one (ba/marker.c), just before the
// game adds the life. If it's a location in this seed, it's sent instead of the life.
RECOMP_HOOK("fxSparkle_extraLife") void on_extra_life_collected(s16 position[3]) {
    u32 location;

    if (!rando_connected()) {
        return;
    }
    location = extra_life_location(position);
    if (!rando_location_exists(location)) {
        return;
    }
    rando_check(location);
    rando_suppress_next_gain(ITEM_16_LIFE);
}

// ---- Brentilda ----
//
// Brentilda n (1-10, her actor's type field) tells fact 0, 1, 2, 0... as B is pressed, as text
// 0x1080 + n * 3 + fact (lair/ch/brentilda.c). Location IDs are 0x19, then n, then the fact.

#define BRENTILDA_TEXT_FIRST (0x1080 + 1 * 3)
#define BRENTILDA_TEXT_LAST  (0x1080 + 10 * 3 + 2)

RECOMP_HOOK("gcdialog_showDialogConditional") void on_dialog_conditional(s32 text_id) {
    s32 n;

    if (!rando_connected() || text_id < BRENTILDA_TEXT_FIRST || text_id > BRENTILDA_TEXT_LAST) {
        return;
    }
    n = text_id - 0x1080;
    rando_check(0x19000000u | ((u32)(n / 3) << 4) | (u32)(n % 3));
}

// ---- Warp cauldrons ----
//
// A cauldron (lair/ch/cauldron.c) goes from state 1 to 2 when Banjo jumps in. If its partner is
// active by then, that jump warps him: the "Warp Cauldron" location for that cauldron.

static Actor* cauldron_actor = NULL;
static s32 cauldron_state = 0;

RECOMP_HOOK("chWarpCauldron_update") void on_cauldron_update(Actor* this) {
    cauldron_actor = this;
    cauldron_state = this->state;
}

RECOMP_HOOK_RETURN("chWarpCauldron_update") void after_cauldron_update(void) {
    Actor* this = cauldron_actor;
    s32 n;

    cauldron_actor = NULL;
    if (this == NULL || !rando_connected() || this->modelCacheIndex != ACTOR_23B_WARP_CAULDRON) {
        return;
    }
    n = this->actorTypeSpecificField;
    if (cauldron_state == 1 && this->state == 2 && n >= 1 && n <= 10
        && fileProgressFlag_get(FILEPROG_49_PINK_CAULDRON_1_ACTIVE + ((n - 1) ^ 1))) {
        rando_check(0x0F000000u | (u32)n);
    }
}

// ---- Furnace Fun tiles (lair/code_5ED0.c) ----
//
// Clearing a question tile on the board is its check (option furnace_fun_sanity). The tiles are
// numbered by their quiz flag, 401..495, the same as the location IDs' low bits. This marks a tile
// cleared: answered right, skipped with a Joker Card, or a special tile failed. It's also called for
// the tiles already cleared when the board loads, which only re-sends checks.
RECOMP_HOOK("lair_func_8038C640") void on_furnace_fun_tile_cleared(s32 tile, void* tile_info) {
    if (rando_connected() && tile >= 401 && tile <= 495) {
        rando_check(0x1C000000u | (u32)tile);
    }
}
