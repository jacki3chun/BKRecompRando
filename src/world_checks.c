// Checks in the worlds that aren't counted items: witch switches, GV's SNS switch, and the things
// Banjo carries to someone (Chimpy's orange, Blubber's gold, FP's presents, CCW's caterpillars
// and acorns). Carried things still work as in the base game: picking one up only sends its check.
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

Actor* marker_getActor(ActorMarker* marker);

#define AP_LOC_WITCH_SWITCH(n) (0x0E000000u | (u32)(n))
#define AP_LOC_SNS_SWITCH 0x11000001u
#define AP_LOC_ORANGE 0x15000001u
#define AP_LOC_GOLD(sum16) (0x0C000000u | (u32)(u16)(sum16))
#define AP_LOC_PRESENT(n) (0x12000000u | (u32)(n))  // 0x1FF red, 0x1FE green, 0x1FD blue
#define AP_LOC_CATERPILLAR(map, sum16) (0x13000000u | (((u32)(map) & 0xFF) << 16) | (u32)(u16)(sum16))
#define AP_LOC_ACORN(n) (0x14000000u | (u32)(n))

// Witch switches, in location order (MM, TTC, CC, BGS, FP, GV, MMM, RBB, CCW): their flags.
static const s16 witch_switch_flags[9] = {
    FILEPROG_18_MM_WITCH_SWITCH_JIGGY_PRESSED, FILEPROG_1A_TTC_WITCH_SWITCH_JIGGY_PRESSED,
    FILEPROG_9A_CC_WITCH_SWITCH_PRESSED, FILEPROG_9F_BGS_WITCH_SWITCH_JIGGY_PRESSED,
    FILEPROG_47_FP_WITCH_SWITCH_JIGGY_PRESSED, FILEPROG_A0_GV_WITCH_SWITCH_JIGGY_PRESSED,
    FILEPROG_19_MMM_WITCH_SWITCH_JIGGY_PRESSED, FILEPROG_1C_RBB_WITCH_SWITCH_JIGGY_PRESSED,
    FILEPROG_46_CCW_WITCH_SWITCH_JIGGY_PRESSED,
};

// Per frame while connected and in gameplay.
void rando_world_checks_update(void) {
    s32 i;
    for (i = 0; i < 9; i++) {
        if (fileProgressFlag_get(witch_switch_flags[i])) {
            rando_check(AP_LOC_WITCH_SWITCH(i + 1));
        }
    }
    if (fileProgressFlag_get(FILEPROG_A3_GV_SNS_SWITCH_PRESSED)) {
        rando_check(AP_LOC_SNS_SWITCH);
    }
}

// ---- Orange, gold, presents (core2/code_509D0.c) ----

RECOMP_HOOK("__chLevelCollectible_collide") void on_level_collectible(ActorMarker* marker, ActorMarker* other) {
    Actor* this;
    s32 sum;

    if (!rando_connected()) {
        return;
    }
    this = marker_getActor(marker);
    if (this->state != 1 && this->state != 2) {
        return;
    }
    sum = (s32)this->position[0] + (s32)this->position[1] + (s32)this->position[2];
    switch (marker->id) {
        case MARKER_36_ORANGE_COLLECTIBLE: rando_check(AP_LOC_ORANGE); break;
        case MARKER_37_GOLD_BULLION: rando_check(AP_LOC_GOLD(sum)); break;
        case MARKER_1FF_RED_PRESENT_COLLECTIBLE: rando_check(AP_LOC_PRESENT(0x1FF)); break;
        case MARKER_1FE_GREEN_PRESENT_COLLECTIBLE: rando_check(AP_LOC_PRESENT(0x1FE)); break;
        case MARKER_1FD_BLUE_PRESENT_COLLECTIBLE: rando_check(AP_LOC_PRESENT(0x1FD)); break;
        default: break;
    }
}

// ---- Caterpillars and acorns (CCW) ----
//
// Caterpillars crawl, so each is known by where it was first seen in the map, which is its
// position in the setup file. A caterpillar or acorn calls func_8028F030 from its update when
// Banjo picks it up.

#define SEEN_MAX 24
typedef struct {
    Actor* actor;
    s32 sum;
} Seen;
static Seen seen[SEEN_MAX];
static s32 seen_count = 0;
static s32 seen_map = -1;
static Actor* updating = NULL;

static s32 first_seen_sum(Actor* this) {
    s32 i;
    if ((s32)map_get() != seen_map) {
        seen_map = (s32)map_get();
        seen_count = 0;
    }
    for (i = 0; i < seen_count; i++) {
        if (seen[i].actor == this) {
            return seen[i].sum;
        }
    }
    if (seen_count < SEEN_MAX) {
        seen[seen_count].actor = this;
        seen[seen_count].sum = (s32)this->position[0] + (s32)this->position[1] + (s32)this->position[2];
        seen_count++;
        return seen[seen_count - 1].sum;
    }
    return -1;
}

RECOMP_HOOK("chcaterpillar_update") void on_caterpillar_update(Actor* this) {
    updating = this;
    first_seen_sum(this);
}

RECOMP_HOOK_RETURN("chcaterpillar_update") void after_caterpillar_update(void) {
    updating = NULL;
}

// The acorn's update (CCW/code_61E0.c).
RECOMP_HOOK("func_8038C7A8") void on_acorn_update(Actor* this) {
    updating = this;
    first_seen_sum(this);
}

RECOMP_HOOK_RETURN("func_8038C7A8") void after_acorn_update(void) {
    updating = NULL;
}

// Acorn numbers by map and setup position sum (the apworld's names: 1 behind the upper window
// (water supply), 2 edge and 3 middle of the circular gap path, 4 the ledge below it, 5 the lower
// sloped path, 6 inside Nabnut's house).
static u32 acorn_location(s32 sum) {
    switch ((s32)map_get()) {
        case MAP_63_CCW_AUTUMN_NABNUTS_WATER_SUPPLY: return AP_LOC_ACORN(1);
        case MAP_60_CCW_AUTUMN_NABNUTS_HOUSE: return AP_LOC_ACORN(6);
        default: break;
    }
    switch ((u16)sum) {
        case 0x29F7: return AP_LOC_ACORN(2);
        case 0x268C: return AP_LOC_ACORN(3);
        case 0x22B2: return AP_LOC_ACORN(4);
        case 0x121D: return AP_LOC_ACORN(5);
        default: return 0;
    }
}

RECOMP_HOOK("func_8028F030") void on_carried_object_collected(s32 actor_id) {
    s32 sum;

    if (!rando_connected() || updating == NULL) {
        return;
    }
    sum = first_seen_sum(updating);
    if (actor_id == ACTOR_2A2_CATERPILLAR) {
        rando_check(AP_LOC_CATERPILLAR(map_get(), sum));
    } else if (actor_id == ACTOR_2A9_ACORN) {
        u32 location = acorn_location(sum);
        if (location != 0) {
            rando_check(location);
        }
    }
}

// ---- CCW's season switches (CCW/code_2B00.c) ----
//
// Pressing a season's switch is a check; its door opens only once the season's item is received
// (lair.c sets the flag). The switch still plays its cutscene, and the door stays shut without the
// item.

#define AP_LOC_SEASON_SWITCH(season) (0x1B000001u + (u32)(season))

// The switch's update.
RECOMP_HOOK("func_80388FD4") void on_season_switch_update(Actor* this) {
    if (rando_connected() && this->initialized && this->state == 4 && this->unk38_0) {
        rando_check(AP_LOC_SEASON_SWITCH(this->unk10_12));
    }
}

// The door's update: a switch pressed without the season's item doesn't raise it.
RECOMP_HOOK("func_80389268") void on_season_door_update(Actor* this) {
    s32 season;
    if (!rando_connected() || !this->initialized || this->state != 1) {
        return;
    }
    season = this->unk10_12;
    if (levelSpecificFlags_get(season + 7) && !rando_season_received(season)) {
        levelSpecificFlags_set(season + 7, FALSE);
    }
}

// ---- BGS: Mr. Vile's holes (BGS/ch/yumblie.c) ----
//
// Eating a Yumblie or Grumblie in Mr. Vile's game is the check for its hole, named by the
// position in the setup file (0x1B | x << 12 | z, 12 bits each). They don't move.

RECOMP_HOOK("chyumblie_set_state") void on_yumblie_state(Actor* this, s32 next_state) {
    s32 x, z;
    if (!rando_connected() || next_state != 5 || this->state >= 5) {
        return;
    }
    x = (s32)this->position[0];
    z = (s32)this->position[2];
    rando_check(0x1B000000u | (((u32)x & 0xFFF) << 12) | ((u32)z & 0xFFF));
}
