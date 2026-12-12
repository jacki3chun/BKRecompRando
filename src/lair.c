// Gruntilda's Lair: note door costs, world unlocks and Jiggy thresholds, all set by the seed.
//
// - Note doors open at the costs in the slot data (the doors still show the base game's numbers).
// - Worlds open when their "Open <world>" item is received, not when their puzzle is finished.
//   Mumbo's Mountain is open from the start.
// - Threshold mode: receiving enough Jiggies checks "Level Unlock: Nth World", which holds an
//   Open item.
// - Warp cauldrons work only once their colour's item is received; receiving it activates the
//   pair and checks both "Activate ... Cauldron" locations. Double Health comes from its item;
//   finishing the Double Health puzzle is a check.
// - Water switches, Cheato's spells: checks when their flags are set.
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
#define AP_LOC_CAULDRON_ACTIVATE(n) (0x17000000u | (u32)(n))
#define AP_LOC_WATER_SWITCH(n) (0x10000000u | (u32)(n))
#define AP_LOC_CHEATO(n) (0x1A000000u | (u32)(n))
#define AP_LOC_DOUBLE_HEALTH_PUZZLE 0x0C00000Bu

#define AP_ITEM_CAULDRON_FIRST 0x0001FFD0u  // Purple, Green, Orange, Yellow
#define AP_ITEM_CAULDRON_LAST  0x0001FFD3u
#define AP_ITEM_DOUBLE_HEALTH  0x0001FBE9u

// The cauldrons each colour's item activates: their numbers (the actor's type field, and the
// AP location numbers); a cauldron's active flag is FILEPROG_49 + number - 1.
static const u8 cauldron_pairs[4][2] = {{1, 2}, {3, 4}, {5, 6}, {9, 10}};
#define CAULDRON_FLAG(n) (FILEPROG_49_PINK_CAULDRON_1_ACTIVE + (n) - 1)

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
static u32 cauldrons_received = 0;  // bit n: cauldron colour n
static bool double_health_received = FALSE;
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

// CCW's seasons (Spring, Summer, Autumn, Winter): their items, and the flags that open their doors.
#define AP_ITEM_SEASON_FIRST 0x0001FFC0u
#define AP_ITEM_SEASON_LAST  0x0001FFC3u
static u32 seasons_received = 0;

bool rando_season_received(s32 season) {
    return (seasons_received >> season) & 1;
}

bool rando_lair_is_open_item(u32 id) {
    return (id >= AP_ITEM_SEASON_FIRST && id <= AP_ITEM_SEASON_LAST)
        || (id >= AP_ITEM_OPEN_FIRST && id <= AP_ITEM_OPEN_LAST)
        || (id >= AP_ITEM_CAULDRON_FIRST && id <= AP_ITEM_CAULDRON_LAST) || id == AP_ITEM_DOUBLE_HEALTH;
}

void rando_lair_clear_received(void) {
    open_received = 0;
    cauldrons_received = 0;
    double_health_received = FALSE;
    seasons_received = 0;
    doors_sent = 0;
}

void rando_lair_receive(u32 id, bool announce) {
    u32 n;

    if (id >= AP_ITEM_CAULDRON_FIRST && id <= AP_ITEM_CAULDRON_LAST) {
        cauldrons_received |= 1u << (id - AP_ITEM_CAULDRON_FIRST);
        return;
    }
    if (id == AP_ITEM_DOUBLE_HEALTH) {
        double_health_received = TRUE;
        return;
    }
    if (id >= AP_ITEM_SEASON_FIRST && id <= AP_ITEM_SEASON_LAST) {
        seasons_received |= 1u << (id - AP_ITEM_SEASON_FIRST);
        return;
    }
    n = id - AP_ITEM_OPEN_FIRST;
    open_received |= 1u << n;
    if (announce) {
        notify_highlight("Unlocked", open_names[n]);
    }
}

Actor* actorArray_findActorFromActorId(s32 actor_id);
void marker_despawn(ActorMarker* marker);

static void despawn_actor(s32 actor_id) {
    Actor* actor = actorArray_findActorFromActorId(actor_id);
    if (actor != NULL) {
        marker_despawn(actor->marker);
    }
}

static void turn_actor(s32 actor_id, f32 yaw, f32 pitch) {
    Actor* actor = actorArray_findActorFromActorId(actor_id);
    if (actor != NULL) {
        if (yaw != 0.0f) actor->yaw = yaw;
        if (pitch != 0.0f) actor->pitch = pitch;
    }
}

// A world entrance only checks its flag when its room loads (lair/code_0.c). When a world is
// unlocked while its entrance is already in the scene, open it the same way right away.
static void open_entrance_now(s32 flag) {
    if (level_get() != LEVEL_6_LAIR) {
        return;
    }
    switch (flag) {
        case FILEPROG_31_MM_OPEN:  turn_actor(ACTOR_20E_MM_ENTRANCE_DOOR, 270.0f, 0.0f); break;
        case FILEPROG_32_TTC_OPEN: turn_actor(ACTOR_211_TCC_ENTRANCE_CHEST_LID, 0.0f, 90.0f); break;
        case FILEPROG_33_CC_OPEN:  despawn_actor(ACTOR_212_CC_ENTRANCE_BARS); break;
        case FILEPROG_34_BGS_OPEN: turn_actor(ACTOR_210_BGS_ENTRANCE_DOOR, 90.0f, 0.0f); break;
        case FILEPROG_35_FP_OPEN:  despawn_actor(ACTOR_235_FP_ENTANCE_DOOR); despawn_actor(0x236); break;
        case FILEPROG_36_GV_OPEN:  despawn_actor(ACTOR_226_GV_ENTRANCE); break;
        case FILEPROG_37_MMM_OPEN: turn_actor(ACTOR_228_MMM_ENTRANCE_DOOR, 90.0f, 0.0f); break;
        case FILEPROG_38_RBB_OPEN: despawn_actor(ACTOR_20F_RBB_ENTRANCE_DOOR); break;
        case FILEPROG_39_CCW_OPEN: despawn_actor(ACTOR_234_CCW_ENTRANCE_DOOR); break;
        default: break;  // the Door of Grunty opens next time its room loads
    }
}

static void set_flag(s32 flag) {
    if (!fileProgressFlag_get(flag)) {
        setting_flag = TRUE;
        fileProgressFlag_set(flag, TRUE);
        setting_flag = FALSE;
        open_entrance_now(flag);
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
    for (i = 0; i < 4; i++) {
        if (cauldrons_received & (1u << i)) {
            set_flag(CAULDRON_FLAG(cauldron_pairs[i][0]));
            set_flag(CAULDRON_FLAG(cauldron_pairs[i][1]));
            rando_check(AP_LOC_CAULDRON_ACTIVATE(cauldron_pairs[i][0]));
            rando_check(AP_LOC_CAULDRON_ACTIVATE(cauldron_pairs[i][1]));
        }
    }
    for (i = 0; i < 4; i++) {
        if ((seasons_received & (1u << i)) && !fileProgressFlag_get(FILEPROG_8B_CCW_SPRING_OPEN + i)) {
            set_flag(FILEPROG_8B_CCW_SPRING_OPEN + i);
            if (map_get() == MAP_40_CCW_HUB) {
                levelSpecificFlags_set(i + 7, TRUE);  // the season's door rises now (CCW/code_2B00.c)
            }
        }
    }
    if (double_health_received && !fileProgressFlag_get(FILEPROG_B9_DOUBLE_HEALTH)) {
        set_flag(FILEPROG_B9_DOUBLE_HEALTH);
        rando_health_refresh();
    }
    for (i = 0; i < 3; i++) {
        if (fileProgressFlag_get(FILEPROG_22_WATER_SWITCH_1_PRESSED + 2 * i)) {
            rando_check(AP_LOC_WATER_SWITCH(i + 1));
        }
        if (fileProgressFlag_get(FILEPROG_AD_CHEATO_BLUEEGGS_UNLOCKED + i)) {
            rando_check(AP_LOC_CHEATO(i + 1));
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

// Only the randomizer opens worlds and CCW's seasons, activates warp cauldrons and gives Double Health: finishing a
// puzzle or jumping into a cauldron doesn't. The flag is put back after the game sets it.
static s32 blocked_flag = -1;
static bool blocked_was_set = FALSE;

static bool is_world_flag(s32 flag) {
    return (flag >= FILEPROG_31_MM_OPEN && flag <= FILEPROG_39_CCW_OPEN) || flag == FILEPROG_E2_DOOR_OF_GRUNTY_OPEN
        || (flag >= FILEPROG_49_PINK_CAULDRON_1_ACTIVE && flag <= FILEPROG_52_YELLOW_CAULDRON_2_ACTIVE)
        || flag == FILEPROG_B9_DOUBLE_HEALTH
        || (flag >= FILEPROG_8B_CCW_SPRING_OPEN && flag <= FILEPROG_8E_CCW_WINTER_OPEN);
}

RECOMP_HOOK("fileProgressFlag_set") void on_progress_flag_set(enum file_progress_e index, s32 set) {
    blocked_flag = -1;
    if (rando_connected() && !setting_flag && index == FILEPROG_B9_DOUBLE_HEALTH && set) {
        rando_check(AP_LOC_DOUBLE_HEALTH_PUZZLE);  // the Double Health puzzle was finished
    }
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

// Stepping near a world puzzle's podium (or the Door of Grunty's) explains that the puzzle isn't
// needed and what opens the door instead, since nothing in the game says so.
#define PODIUM_NEAR 300
#define PODIUM_FINAL 10

s32 subaddie_playerIsWithinSphereAndActive(Actor* this, s32 dist);

static u32 podiums_near = 0;  // bit n: Banjo is near podium n

// u32 to decimal (mods have no sprintf).
static void format_u32(char* out, u32 value) {
    char digits[12];
    s32 len = 0;
    s32 i;
    do {
        digits[len++] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0 && len < 11);
    for (i = 0; i < len; i++) {
        out[i] = digits[len - 1 - i];
    }
    out[len] = '\0';
}

static void explain_podium(s32 picture) {
    static char need[24];
    static char have[16];
    u32 jiggies = rando_jiggies_received();
    s32 i;

    notify_message("Puzzles aren't needed in Archipelago");
    format_u32(have, jiggies);
    if (picture == PODIUM_FINAL) {
        if (open_received & (1u << 8)) {
            notify_pieces("You have", "Open Final Battle", "- if the door is shut, leave the room and come back", NULL);
        } else if (threshold_mode) {
            format_u32(need, thresholds[THRESHOLDS - 1]);
            notify_pieces("The door opens at", need, "Jiggies received, you have", have);
        } else {
            notify_pieces("The door opens when you receive", "Open Final Battle", NULL, NULL);
        }
        return;
    }
    if (threshold_mode) {
        // The next world threshold not reached yet; the last threshold is the final battle's.
        for (i = 0; i < THRESHOLDS - 1; i++) {
            if (jiggies < thresholds[i]) {
                format_u32(need, thresholds[i]);
                notify_pieces("The next world opens at", need, "Jiggies received, you have", have);
                return;
            }
        }
    } else {
        notify_pieces("Worlds open when you receive their", "Open", "items", NULL);
    }
}

RECOMP_HOOK("updateJigsawPictureActor") void on_jigsaw_podium_update(Actor* this) {
    s32 picture = this->actorTypeSpecificField;
    bool near;

    if (!rando_connected() || picture < 1 || picture > PODIUM_FINAL) {
        return;
    }
    near = subaddie_playerIsWithinSphereAndActive(this, PODIUM_NEAR) != 0;
    if (near && !(podiums_near & (1u << picture))) {
        explain_podium(picture);
    }
    if (near) {
        podiums_near |= 1u << picture;
    } else {
        podiums_near &= ~(1u << picture);
    }
}
