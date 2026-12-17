// Received items, and keeping the game's own counters from counting collected checks.
#include "apcommon.h"
#include "recomputils.h"

// ---- Undoing the game's +1 when a check is collected ----
//
// When the player collects a randomized Jiggy, Mumbo Token or Empty Honeycomb, the game adds 1
// to that item's counter right after marking the location collected. Hooks can't skip that, so
// rando_suppress_next_gain subtracts 1 first, and the game's +1 lands back on the old value.
// The counter can't go below 0, so from 0 it ends up at 1 instead: the frame update puts it back.
// Subtracting before (rather than only fixing it next frame) also matters for honeycombs:
// the game starts the health upgrade as soon as the counter reaches 6.

typedef struct {
    s32 item;
    s32 value;
    bool pending;
} SuppressedGain;

#define MAX_SUPPRESSED 4
static SuppressedGain suppressed[MAX_SUPPRESSED];

void rando_suppress_next_gain(enum item_e item) {
    s32 i;
    s32 count = item_getCount(item);

    if (rando_in_demo_playback()) {
        return;  // a demo's pickups aren't checks
    }

    if (count > 0) {
        item_adjustByDiff(item, -1, TRUE);
    }
    for (i = 0; i < MAX_SUPPRESSED; i++) {
        if (!suppressed[i].pending) {
            suppressed[i].item = item;
            suppressed[i].value = count;
            suppressed[i].pending = TRUE;
            return;
        }
    }
}

void rando_suppress_update(void) {
    s32 i;
    for (i = 0; i < MAX_SUPPRESSED; i++) {
        if (suppressed[i].pending) {
            s32 diff = suppressed[i].value - item_getCount(suppressed[i].item);
            if (diff != 0) {
                item_adjustByDiff(suppressed[i].item, diff, TRUE);
            }
            suppressed[i].pending = FALSE;
        }
    }
}

// ---- Totals derived from received items ----
//
// Honeycomb pieces and Notes are counted from the received-items list rather than kept in the
// save, so they are always right for the current game file after a reload.

static u32 honeycombs_received = 0;
static u32 notes_received = 0;
// Jiggies among the received items applied to the current game file; FALSE until a file's
// items are counted (back at file select, until the next file loads).
static u32 jiggies_applied = 0;
static bool jiggies_known = FALSE;

static bool is_jiggy(u32 id) {
    return id == AP_ITEM_JIGGY || id == AP_ITEM_JIGGY_FILLER;
}

static bool is_honeycomb(u32 id) {
    return id == AP_ITEM_EMPTY_HONEYCOMB;
}

static bool is_note(u32 id) {
    return id == AP_ITEM_NOTE || id == AP_ITEM_NOTE_FILLER;
}

// Max health is 5, plus 1 per 6 honeycomb pieces, up to 8 (16 with the Double Health cheat).
// Sets the counters without the HUD popping up; used after the game recalculates them.
static void apply_health_from_received(void) {
    s32 pieces = (s32)(honeycombs_received % 6);
    s32 upgrades = (s32)(honeycombs_received / 6);
    s32 total;

    if (fileProgressFlag_get(FILEPROG_B9_DOUBLE_HEALTH)) {
        total = 16;
    } else {
        total = 5 + (upgrades < 3 ? upgrades : 3);
    }
    if (item_getCount(ITEM_13_EMPTY_HONEYCOMB) != pieces) {
        item_adjustByDiff(ITEM_13_EMPTY_HONEYCOMB, pieces - item_getCount(ITEM_13_EMPTY_HONEYCOMB), TRUE);
    }
    if (item_getCount(ITEM_15_HEALTH_TOTAL) != total) {
        item_adjustByDiff(ITEM_15_HEALTH_TOTAL, total - item_getCount(ITEM_15_HEALTH_TOTAL), TRUE);
    }
}

// Recounts the totals from the first `handled` received items (the ones already applied to
// the current game file), then fixes health. Called when a game file's progress is loaded.
void rando_items_recount(u32 handled) {
    u32 i;
    honeycombs_received = 0;
    notes_received = 0;
    jiggies_applied = 0;
    rando_moves_clear_received();
    rando_lair_clear_received();
    rando_jinjos_clear_received();
    rando_mumbo_clear_received();
    rando_sns_clear_received();
    for (i = 0; i < handled; i++) {
        u32 id = rando_get_item(i);
        if (AP_ITEM_IS_MOVE(id)) {
            rando_moves_receive(id & 0xFF);
        } else if (rando_lair_is_open_item(id)) {
            rando_lair_receive(id, FALSE);
        } else if (rando_jinjos_is_item(id)) {
            rando_jinjos_receive(id);
        } else if (rando_mumbo_is_item(id)) {
            rando_mumbo_receive(id);
        } else if (rando_sns_is_item(id)) {
            rando_sns_receive(id);
        } else if (is_honeycomb(id)) {
            honeycombs_received++;
        } else if (is_note(id)) {
            notes_received++;
        } else if (is_jiggy(id)) {
            jiggies_applied++;
        }
    }
    jiggies_known = TRUE;
    apply_health_from_received();
    recomp_printf("[AP] Recounted: %u honeycomb pieces, %u notes, %u jiggies\n", honeycombs_received, notes_received, jiggies_applied);
}

void rando_health_refresh(void) {
    apply_health_from_received();
}

// The game recalculates max health from collected honeycomb locations on every map change
// (gc/section.c) and when a file loads; replace that with the received pieces.
RECOMP_HOOK_RETURN("func_8034789C") void after_health_recalc(void) {
    if (rando_connected()) {
        apply_health_from_received();
    }
}

// Note doors (and the Lair's note counter) check the total of every level's best note score.
// In the randomizer they check the Notes received instead.
RECOMP_PATCH s32 itemscore_noteScores_getTotal(void) {
    s32 total = 0;
    s32 level;

    if (rando_connected()) {
        return (s32)notes_received;
    }
    for (level = 1; level < 0xE; level++) {
        total += itemscore_noteScores_get(level);
    }
    return total;
}

void rando_give_item(u32 item_id) {
    switch (item_id) {
        case AP_ITEM_JIGGY:
        case AP_ITEM_JIGGY_FILLER:
            jiggies_applied++;
            item_adjustByDiffWithHud(ITEM_26_JIGGY_TOTAL, 1);
            break;
        case AP_ITEM_MUMBO_TOKEN:
        case AP_ITEM_MUMBO_TOKEN_FILLER:
            item_adjustByDiffWithHud(ITEM_1C_MUMBO_TOKEN, 1);
            break;
        case AP_ITEM_EMPTY_HONEYCOMB:
            honeycombs_received++;
            item_adjustByDiffWithHud(ITEM_13_EMPTY_HONEYCOMB, 1);
            // Same as collecting a piece in the base game: at 6 the health upgrade plays.
            if (item_getCount(ITEM_13_EMPTY_HONEYCOMB) >= 6) {
                gcpausemenu_80314AC8(0);
            }
            break;
        case AP_ITEM_NOTE:
        case AP_ITEM_NOTE_FILLER:
            notes_received++;
            break;
        case AP_ITEM_HEALTH_REFILL:
            item_adjustByDiffWithHud(ITEM_14_HEALTH, 1);
            break;
        case AP_ITEM_EGG_REFILL:
            item_adjustByDiffWithHud(ITEM_D_EGGS, 10);
            break;
        case AP_ITEM_RED_FEATHER_REFILL:
            item_adjustByDiffWithHud(ITEM_F_RED_FEATHER, 5);
            break;
        case AP_ITEM_GOLD_FEATHER_REFILL:
            item_adjustByDiffWithHud(ITEM_10_GOLD_FEATHER, 2);
            break;
        case AP_ITEM_EXTRA_LIFE:
            item_adjustByDiffWithHud(ITEM_16_LIFE, 1);
            break;
        default:
            if (AP_ITEM_IS_MOVE(item_id)) {
                rando_moves_receive(item_id & 0xFF);
                break;
            }
            if (rando_lair_is_open_item(item_id)) {
                rando_lair_receive(item_id, TRUE);
                break;
            }
            if (rando_jinjos_is_item(item_id)) {
                rando_jinjos_receive(item_id);
                break;
            }
            if (rando_mumbo_is_item(item_id)) {
                rando_mumbo_receive(item_id);
                break;
            }
            if (rando_sns_is_item(item_id)) {
                rando_sns_receive(item_id);
                break;
            }
            recomp_printf("[AP] Received unhandled item 0x%08X\n", item_id);
            break;
    }
}

// Mumbo checks the Mumbo Tokens and takes them when he transforms Banjo (code_4A6F0.c). In the
// randomizer he only checks them: the logic counts every transformation as costing its price out of
// the Tokens received, whatever order they're bought in. A Token payment is handed straight back.
static s32 mumbo_payment = 0;

RECOMP_HOOK("item_adjustByDiffWithHud") void on_item_adjust(enum item_e item, s32 diff) {
    mumbo_payment = (rando_connected() && item == ITEM_1C_MUMBO_TOKEN && diff < 0) ? -diff : 0;
}

RECOMP_HOOK_RETURN("item_adjustByDiffWithHud") void after_item_adjust(void) {
    if (mumbo_payment > 0) {
        s32 refund = mumbo_payment;
        mumbo_payment = 0;
        item_adjustByDiff(ITEM_1C_MUMBO_TOKEN, refund, TRUE);
    }
}

// ---- Jiggy counter ----
//
// The Jiggies in hand are the Jiggies received, minus the pieces placed in the Double Health
// puzzle (the only puzzle that takes Jiggies in the randomizer). The game keeps its own counter
// in the save, which drifts: a Jiggy picked up while disconnected keeps the game's +1 and then
// counts again when its check is sent, and a crash can lose items the server counts as given.
// World unlocks and the Door of Grunty use the received count, so the counter is put back to it.
s32 fileProgressFlag_getN(s32 offset, s32 numBits);

#define DOUBLE_HEALTH_PIECES_FLAG FILEPROG_7F_DOUBLE_HEALTH_PUZZLE_PIECES_PLACED
#define DOUBLE_HEALTH_PIECES_BITS 3

void rando_items_forget_file(void) {
    jiggies_known = FALSE;
}

// Per frame while connected and in gameplay, after the received items are applied.
void rando_jiggies_update(void) {
    s32 target;
    s32 count;

    if (!jiggies_known) {
        return;
    }
    target = (s32)jiggies_applied - fileProgressFlag_getN(DOUBLE_HEALTH_PIECES_FLAG, DOUBLE_HEALTH_PIECES_BITS);
    if (target < 0) {
        target = 0;
    }
    count = item_getCount(ITEM_26_JIGGY_TOTAL);
    if (count != target) {
        item_adjustByDiff(ITEM_26_JIGGY_TOTAL, target - count, TRUE);
    }
}
