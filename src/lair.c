// Gruntilda's Lair: note door costs, world unlocks and Jiggy thresholds, all set by the seed.
//
// - Note doors open at the costs in the slot data (the doors still show the base game's numbers).
// - Worlds open when their "Open <world>" item is received, not when their puzzle is finished.
//   Mumbo's Mountain is open from the start.
// - Threshold mode: receiving enough Jiggies checks "Level Unlock: Nth World", which holds an
//   Open item.
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

void fileProgressFlag_set(enum file_progress_e index, s32 set);

// The Lair overlay's note door cost table (lair/code_0.c), reloaded with the overlay.
extern s16 D_8039347C[12];

#define NOTE_DOORS 12
#define THRESHOLDS 9

#define AP_ITEM_OPEN_FIRST 0x0001FFE3u  // Open TTC .. Open CCW, then Open Final Battle
#define AP_ITEM_OPEN_LAST  0x0001FFEBu
#define AP_LOC_LEVEL_UNLOCK(n) (0x18000000u | (u32)(n))
#define AP_LOC_NOTE_DOOR(vanilla_cost) (0x16000000u | (u32)(vanilla_cost))

static const s16 vanilla_note_door_costs[NOTE_DOORS] = {50, 180, 260, 350, 450, 640, 765, 810, 828, 846, 864, 882};

// The flags the Open items set, in item code order.
static const s16 open_flags[9] = {
    FILEPROG_32_TTC_OPEN, FILEPROG_33_CC_OPEN, FILEPROG_34_BGS_OPEN, FILEPROG_35_FP_OPEN,
    FILEPROG_36_GV_OPEN, FILEPROG_37_MMM_OPEN, FILEPROG_38_RBB_OPEN, FILEPROG_39_CCW_OPEN,
    FILEPROG_E2_DOOR_OF_GRUNTY_OPEN,
};
static const char* open_names[9] = {
    "Treasure Trove Cove", "Clanker's Cavern", "Bubblegloop Swamp", "Freezeezy Peak",
    "Gobi's Valley", "Mad Monster Mansion", "Rusty Bucket Bay", "Click Clock Wood",
    "the final battle",
};

// Base game values until the slot data says otherwise.
static s16 note_door_costs[NOTE_DOORS] = {50, 180, 260, 350, 450, 640, 765, 810, 828, 846, 864, 882};
static u32 thresholds[THRESHOLDS] = {3, 8, 15, 23, 32, 42, 54, 69, 94};
static bool threshold_mode = TRUE;

static u32 open_received = 0;   // bit n: Open item n received
static bool setting_flag = FALSE;
static u32 thresholds_sent = 0;
static u32 doors_sent = 0;  // this session; the server ignores repeats

// Reads a comma-separated list of numbers from the slot data; keeps the defaults if absent.
static void slot_list(const char* key, u32* out, s32 count) {
    static char text[256];
    u32 values[16];
    s32 n = 0;
    s32 i;
    bool digit = FALSE;

    text[0] = '\0';
    rando_get_slotdata_string(key, text);
    values[0] = 0;
    for (i = 0; text[i] != '\0' && n < 16; i++) {
        if (text[i] >= '0' && text[i] <= '9') {
            values[n] = values[n] * 10 + (u32)(text[i] - '0');
            digit = TRUE;
        } else if (digit) {
            n++;
            values[n < 16 ? n : 15] = 0;
            digit = FALSE;
        }
    }
    if (digit) {
        n++;
    }
    if (n != count) {
        return;
    }
    for (i = 0; i < count; i++) {
        out[i] = values[i];
    }
}

void rando_lair_settings_load(void) {
    u32 doors[NOTE_DOORS];
    s32 i;

    for (i = 0; i < NOTE_DOORS; i++) {
        doors[i] = (u32)note_door_costs[i];
    }
    slot_list("note_door_costs", doors, NOTE_DOORS);
    for (i = 0; i < NOTE_DOORS; i++) {
        note_door_costs[i] = (s16)doors[i];
    }
    slot_list("level_unlock_thresholds", thresholds, THRESHOLDS);
    threshold_mode = rando_slot_u32("level_unlock_mode", 0) == 0;
    recomp_printf("[AP] Note doors %d..%d, thresholds %u..%u (mode %d)\n", note_door_costs[0],
                  note_door_costs[NOTE_DOORS - 1], thresholds[0], thresholds[THRESHOLDS - 1], threshold_mode);
}

bool rando_lair_is_open_item(u32 id) {
    return id >= AP_ITEM_OPEN_FIRST && id <= AP_ITEM_OPEN_LAST;
}

void rando_lair_clear_received(void) {
    open_received = 0;
    doors_sent = 0;
}

void rando_lair_receive(u32 id, bool announce) {
    u32 n = id - AP_ITEM_OPEN_FIRST;
    open_received |= 1u << n;
    if (announce) {
        notify_highlight("Unlocked", open_names[n]);
    }
}

static void set_flag(s32 flag) {
    if (!fileProgressFlag_get(flag)) {
        setting_flag = TRUE;
        fileProgressFlag_set(flag, TRUE);
        setting_flag = FALSE;
    }
}

// Per frame while connected and in gameplay.
void rando_lair_update(void) {
    u32 jiggies;
    s32 i;

    set_flag(FILEPROG_31_MM_OPEN);
    for (i = 0; i < 9; i++) {
        if (open_received & (1u << i)) {
            set_flag(open_flags[i]);
        }
    }
    // Opening a note door is a check, named after its base game cost ("GL: Open 50 Note Door").
    for (i = 0; i < NOTE_DOORS; i++) {
        if (!(doors_sent & (1u << i)) && fileProgressFlag_get(FILEPROG_3A_NOTE_DOOR_50_OPEN + i)) {
            doors_sent |= 1u << i;
            rando_check(AP_LOC_NOTE_DOOR(vanilla_note_door_costs[i]));
        }
    }
    if (threshold_mode) {
        jiggies = rando_jiggies_received();
        for (i = 0; i < THRESHOLDS; i++) {
            if (jiggies >= thresholds[i] && !(thresholds_sent & (1u << i))) {
                thresholds_sent |= 1u << i;
                rando_check(AP_LOC_LEVEL_UNLOCK(i + 1));
            }
        }
    }
}

// Only the randomizer opens worlds: finishing a puzzle doesn't. The flag is put back after the
// game sets it.
static s32 blocked_flag = -1;
static bool blocked_was_set = FALSE;

static bool is_world_flag(s32 flag) {
    return (flag >= FILEPROG_31_MM_OPEN && flag <= FILEPROG_39_CCW_OPEN) || flag == FILEPROG_E2_DOOR_OF_GRUNTY_OPEN;
}

RECOMP_HOOK("fileProgressFlag_set") void on_progress_flag_set(enum file_progress_e index, s32 set) {
    blocked_flag = -1;
    if (rando_connected() && !setting_flag && is_world_flag(index)) {
        blocked_flag = index;
        blocked_was_set = fileProgressFlag_get(index);
    }
}

RECOMP_HOOK_RETURN("fileProgressFlag_set") void after_progress_flag_set(void) {
    s32 flag = blocked_flag;
    if (flag >= 0) {
        blocked_flag = -1;
        if (fileProgressFlag_get(flag) != blocked_was_set) {
            setting_flag = TRUE;
            fileProgressFlag_set(flag, blocked_was_set);
            setting_flag = FALSE;
        }
    }
}

// The note door actor's update: put the seed's costs in the overlay's table first.
RECOMP_HOOK("func_80387730") void on_note_door_update(void* actor) {
    s32 i;
    if (!rando_connected()) {
        return;
    }
    for (i = 0; i < NOTE_DOORS; i++) {
        D_8039347C[i] = note_door_costs[i];
    }
}

// World puzzles open nothing in the randomizer, so their podiums act as if already finished and
// Banjo can't step up to spend Jiggies on them. The Double Health puzzle (11) works as usual.
typedef struct {
    s32 placedPieces;
    s32 placedJiggyCount;
    s32 unk8;
} JigsawPictureActorData;

s32 getPictureCost(Actor* this);

RECOMP_PATCH bool isPictureComplete(Actor* this) {
    JigsawPictureActorData* local = (JigsawPictureActorData*)&this->local;

    if (rando_connected() && this->actorTypeSpecificField >= 1 && this->actorTypeSpecificField <= 10) {
        return TRUE;
    }
    return getPictureCost(this) == local->placedJiggyCount;
}
