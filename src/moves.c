// Moves. The save's learned-ability flags keep their vanilla meaning, "taught by Bottles", so
// the Spiral Mountain tutorials advance in order and every newly taught move sends its molehill
// location (0x04000000 | ability). What Banjo can actually do comes from the move items received.
//
// Movement code asks ability_hasLearned; Bottles, molehills, pads and shoes ask the
// ability_isUnlocked wrapper. Both answer from received moves, except that in Spiral Mountain and
// at file select ability_isUnlocked also counts taught moves: the tutorials check the previous
// lesson before teaching the next one, and file select starts a file in the Lair only once every
// Spiral Mountain lesson is done.
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

// Abilities that are AP items: 0x00-0x12 except camera control (0x03). Ability 0x13 (the first
// note door lesson) stays vanilla.
#define AP_MANAGED_ABILITIES (0x7FFFFu & ~(1u << 0x3))

s32 ability_getAllLearned(void);
void ability_setLearned(enum ability_e ability, bool learned);

static u32 received_abilities = 0;
static u32 taught_sent = 0;
static bool taught_resync = TRUE;

void ability_use(s32 used_ability);

void rando_moves_receive(u32 ability) {
    if (ability < 32) {
        received_abilities |= 1u << ability;
    }
}

void rando_moves_clear_received(void) {
    received_abilities = 0;
}

// Called when a game file is loaded: resend every taught move (the glue skips checked ones).
void rando_moves_reset_taught(void) {
    taught_sent = 0;
    taught_resync = TRUE;
}

// The Spiral Mountain jump tutorial teaches the next lesson only after Banjo performs the one
// just taught (abilityprogress.c sets the map flag the tutorial waits on). When that move hasn't
// been received, perform it on the player's behalf so the lessons, and their checks, continue.
static void advance_jump_tutorial(u32 ability) {
    if (!rando_moves_randomized() || map_get() != MAP_1_SM_SPIRAL_MOUNTAIN || (received_abilities & (1u << ability))) {
        return;
    }
    switch (ability) {
        case ABILITY_A_HOLD_A_JUMP_HIGHER: ability_use(0); break; // ABILITY_USED_JUMP
        case ABILITY_7_FEATHERY_FLAP:      ability_use(1); break; // ABILITY_USED_FLAP
        case ABILITY_8_FLAP_FLIP:          ability_use(2); break; // ABILITY_USED_FLIP
    }
}

// With moves not randomized, abilities stay vanilla: each molehill teaches its own move (its
// location still holds that move, so the check is sent as usual).
static bool ability_managed(enum ability_e ability) {
    // Demos replay recorded inputs that expect the base game's moves.
    return rando_connected() && !rando_in_demo_playback() && rando_moves_randomized() && (u32)ability < 32 && (AP_MANAGED_ABILITIES & (1u << ability));
}

RECOMP_PATCH int ability_hasLearned(enum ability_e ability) {
    if (ability_managed(ability)) {
        return (received_abilities & (1u << ability)) != 0;
    }
    return ((u32)ability_getAllLearned() & (1u << ability)) != 0;
}

// Set while Bottles is talked to at a molehill, so the game picks the short, skippable refresher
// dialog instead of the first-time lesson (the check is sent either way).
static s32 molehill_lesson_ability = -1;

RECOMP_PATCH int ability_isUnlocked(enum ability_e ability) {
    if ((s32)ability == molehill_lesson_ability) {
        return TRUE;
    }
    // Spiral Mountain's tutorials, and file select's choice of starting in the Lair (it requires
    // every Spiral Mountain lesson), go by what Bottles taught.
    if (ability_managed(ability) && (map_get() == MAP_1_SM_SPIRAL_MOUNTAIN || map_get() == MAP_91_FILE_SELECT)) {
        return (((u32)ability_getAllLearned() | received_abilities) & (1u << ability)) != 0;
    }
    return ability_hasLearned(ability);
}

// Per frame in gameplay: send a molehill location for each newly taught move.
void rando_moves_update(void) {
    u32 taught = (u32)ability_getAllLearned() & AP_MANAGED_ABILITIES;
    u32 fresh = taught & ~taught_sent;
    u32 ability;
    bool resync = taught_resync;

    taught_resync = FALSE;
    if (fresh == 0) {
        return;
    }
    for (ability = 0; ability < 32; ability++) {
        if (fresh & (1u << ability)) {
            rando_check(AP_LOC_MOVE(ability));
            // Moves already taught when the file loaded aren't a lesson in progress.
            if (!resync) {
                advance_jump_tutorial(ability);
            }
        }
    }
    taught_sent |= fresh;
}

// Molehills outside Spiral Mountain, in the order of the game's moleTable (ch/mole.c), indexed by
// actorTypeSpecificField - 9. Talking to Bottles sends the location, marks the move taught (for
// resending) and always gives the refresher dialog. The last entry is the note door lesson, which
// isn't a location and stays vanilla.
static const u8 molehill_abilities[] = {
    ABILITY_1_BEAK_BOMB, ABILITY_6_EGGS, ABILITY_2_BEAK_BUSTER, ABILITY_10_TALON_TROT,
    ABILITY_D_SHOCK_JUMP, ABILITY_9_FLIGHT, ABILITY_12_WONDERWING, ABILITY_E_WADING_BOOTS,
    ABILITY_11_TURBO_TALON, ABILITY_13_1ST_NOTEDOOR
};

RECOMP_HOOK("chmole_learnAbility") void on_molehill_lesson(Actor* this) {
    s32 index = (s32)this->actorTypeSpecificField - 9;
    if (!rando_connected() || index < 0 || index >= (s32)sizeof(molehill_abilities)) {
        return;
    }
    if (molehill_abilities[index] != ABILITY_13_1ST_NOTEDOOR) {
        rando_check(AP_LOC_MOVE(molehill_abilities[index]));
        if (rando_moves_randomized()) {
            ability_setLearned(molehill_abilities[index], TRUE);
            taught_sent |= 1u << molehill_abilities[index];
            molehill_lesson_ability = molehill_abilities[index];
        }
    }
}

RECOMP_HOOK_RETURN("chmole_learnAbility") void after_molehill_lesson(void) {
    molehill_lesson_ability = -1;
}
