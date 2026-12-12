// Slot options and the goal. The goal is met once every enabled requirement is: defeating
// Gruntilda, receiving a number of Jiggies or Notes, and rescuing a number of Jinjos.
#include "apcommon.h"
#include "recomputils.h"

// Slot data values arrive as strings; a seed made before an option existed has no value for it.
static char slot_value[64];

u32 rando_slot_u32(const char* key, u32 fallback) {
    u32 value = 0;
    s32 i;

    slot_value[0] = '\0';
    rando_get_slotdata_string(key, slot_value);
    if (slot_value[0] < '0' || slot_value[0] > '9') {
        return fallback;
    }
    for (i = 0; slot_value[i] >= '0' && slot_value[i] <= '9'; i++) {
        value = value * 10 + (u32)(slot_value[i] - '0');
    }
    return value;
}

static bool randomize_moves = TRUE;
static bool death_link = FALSE;
static bool goal_gruntilda = TRUE;
static u32 goal_jiggies = 0;
static u32 goal_notes = 0;
static u32 goal_jinjos = 0;

static bool gruntilda_defeated = FALSE;
static bool goal_sent = FALSE;
// Requirements already announced as met (bit 0 Gruntilda, 1 Jiggies, 2 Notes, 3 Jinjos), so each
// is announced once. Requirements met when the session starts aren't announced.
static u32 met_announced = 0;
static bool met_initialized = FALSE;
static u32 counted_items = 0xFFFFFFFF;
static u32 jiggies_received = 0;
static u32 notes_received_total = 0;
static bool jinjos_dirty = TRUE;
static u32 jinjos_rescued = 0;

#define GRUNTILDA_KEY "bk_goal_gruntilda_defeated"

static void count_received(void);

// Called once connected and scouted.
void rando_settings_load(void) {
    rando_lair_settings_load();
    rando_jinjos_settings_load();
    randomize_moves = rando_slot_u32("randomize_moves", 1) != 0;
    death_link = rando_slot_u32("death_link", 0) != 0;
    goal_gruntilda = rando_slot_u32("goal_defeat_gruntilda", 1) != 0;
    goal_jiggies = rando_slot_u32("goal_jiggies", 0);
    goal_notes = rando_slot_u32("goal_notes", 0);
    goal_jinjos = rando_slot_u32("goal_jinjos", 0);
    if (!goal_gruntilda && goal_jiggies == 0 && goal_notes == 0 && goal_jinjos == 0) {
        goal_gruntilda = TRUE;
    }
    gruntilda_defeated = rando_get_datastorage_u32_sync(GRUNTILDA_KEY) != 0;
    recomp_printf("[AP] Options: moves %d, goal gruntilda %d jiggies %u notes %u jinjos %u\n",
                  randomize_moves, goal_gruntilda, goal_jiggies, goal_notes, goal_jinjos);
}

u32 rando_jiggies_received(void) {
    count_received();
    return jiggies_received;
}

bool rando_death_link_enabled(void) {
    return death_link;
}

bool rando_moves_randomized(void) {
    return randomize_moves;
}

void rando_goal_gruntilda_defeated(void) {
    if (!gruntilda_defeated) {
        gruntilda_defeated = TRUE;
        rando_set_datastorage_u32_async(GRUNTILDA_KEY, 1);
    }
}

// A Jinjo location was just checked.
void rando_goal_jinjo_rescued(void) {
    jinjos_dirty = TRUE;
}

static void count_received(void) {
    u32 size = rando_get_items_size();
    u32 i;

    if (size == counted_items) {
        return;
    }
    jiggies_received = 0;
    notes_received_total = 0;
    for (i = 0; i < size; i++) {
        u32 id = rando_get_item(i);
        if (id == AP_ITEM_JIGGY || id == AP_ITEM_JIGGY_FILLER) {
            jiggies_received++;
        } else if (id == AP_ITEM_NOTE || id == AP_ITEM_NOTE_FILLER) {
            notes_received_total++;
        }
    }
    counted_items = size;
}

// Jinjo locations: 0x06, level, Jinjo marker 0x5A-0x5E.
static void count_jinjos(void) {
    u32 level;
    u32 marker;

    if (!jinjos_dirty) {
        return;
    }
    jinjos_rescued = 0;
    for (level = 1; level <= 0xD; level++) {
        for (marker = 0x5A; marker <= 0x5E; marker++) {
            u32 location = AP_LOC_JINJO(level, marker);
            if (rando_location_exists(location) && rando_location_is_checked(location)) {
                jinjos_rescued++;
            }
        }
    }
    jinjos_dirty = FALSE;
}

static void announce(u32 bit, u32 met, const char* text) {
    if ((met & bit) && !(met_announced & bit)) {
        if (met_initialized) {
            notify_message(text);
        }
        met_announced |= bit;
    }
}

// Per frame once connected.
void rando_goal_update(void) {
    u32 met = 0;
    u32 needed = 0;

    if (goal_sent) {
        return;
    }
    count_received();
    count_jinjos();

    if (goal_gruntilda) {
        needed |= 1;
        if (gruntilda_defeated) met |= 1;
    }
    if (goal_jiggies) {
        needed |= 2;
        if (jiggies_received >= goal_jiggies) met |= 2;
    }
    if (goal_notes) {
        needed |= 4;
        if (notes_received_total >= goal_notes) met |= 4;
    }
    if (goal_jinjos) {
        needed |= 8;
        if (jinjos_rescued >= goal_jinjos) met |= 8;
    }

    // Requirements other than the last one get their own message.
    if (met != needed) {
        announce(2, met, "Goal: Jiggies collected!");
        announce(4, met, "Goal: Notes collected!");
        announce(8, met, "Goal: Jinjos rescued!");
        announce(1, met, "Goal: Gruntilda defeated!");
    }
    met_initialized = TRUE;

    if (met == needed) {
        rando_complete_goal();
        goal_sent = TRUE;
        notify_message("Goal complete!");
    }
}
