// Mumbo's transformations are items. Receiving one sets the game's "paid for" flag for it, so
// Mumbo transforms Banjo for free from then on. Without it, Mumbo acts as if Banjo had no Tokens.
// "Mumbo's Transformation (...)" is a check reached by being at Mumbo with his price in Tokens.
// (Mumbo never takes Tokens in the randomizer: see items.c.)
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

#define AP_ITEM_TRANSFORM_FIRST 0x0001FFB0u  // Termite, Pumpkin, Walrus, Crocodile, Bee
#define AP_ITEM_TRANSFORM_LAST  0x0001FFB4u
#define AP_LOC_TRANSFORM(t) (0x0D000000u | (u32)((t) - 1))  // Termite 1 .. Bee 5

void fileProgressFlag_set(enum file_progress_e index, s32 set);
enum transformation_e player_getTransformation(void);

extern u8 D_8037DDF0;  // the transformation this level's Mumbo gives (code_4A6F0.c)

static const s32 transform_cost[5] = {5, 20, 15, 10, 25};  // Termite, Pumpkin, Walrus, Croc, Bee
static const char* transform_names[5] = {"Termite", "Pumpkin", "Walrus", "Crocodile", "Bee"};

static u32 transforms_received = 0;  // bit n: TRANSFORM_2_TERMITE + n

bool rando_mumbo_is_item(u32 id) {
    return id >= AP_ITEM_TRANSFORM_FIRST && id <= AP_ITEM_TRANSFORM_LAST;
}

void rando_mumbo_clear_received(void) {
    transforms_received = 0;
}

void rando_mumbo_receive(u32 id) {
    transforms_received |= 1u << (id - AP_ITEM_TRANSFORM_FIRST);
}

// Per frame while connected and in gameplay.
void rando_mumbo_update(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        if ((transforms_received & (1u << i)) && !fileProgressFlag_get(FILEPROG_90_PAID_TERMITE_COST + i)) {
            fileProgressFlag_set(FILEPROG_90_PAID_TERMITE_COST + i, TRUE);
        }
    }
}

static s32 hidden_tokens = 0;
static s32 notified_map = -1;  // the map the "needs the item" notice was last shown in

RECOMP_HOOK("chMumbo_update") void on_mumbo_update(Actor* this) {
    s32 t = D_8037DDF0;
    s32 n = t - TRANSFORM_2_TERMITE;
    s32 tokens;

    hidden_tokens = 0;
    if (!rando_connected() || n < 0 || n > 4) {
        return;
    }
    tokens = item_getCount(ITEM_1C_MUMBO_TOKEN);
    if (tokens >= transform_cost[n]) {
        rando_check(AP_LOC_TRANSFORM(t));
    }
    if (!(transforms_received & (1u << n)) && player_getTransformation() == TRANSFORM_1_BANJO) {
        if (notified_map != (s32)map_get()) {
            notified_map = (s32)map_get();
            notify_highlight("Mumbo needs the item", transform_names[n]);
        }
        if (tokens > 0) {
            hidden_tokens = tokens;
            item_adjustByDiff(ITEM_1C_MUMBO_TOKEN, -tokens, TRUE);
        }
    }
}

RECOMP_HOOK_RETURN("chMumbo_update") void after_mumbo_update(void) {
    if (hidden_tokens > 0) {
        item_adjustByDiff(ITEM_1C_MUMBO_TOKEN, hidden_tokens, TRUE);
        hidden_tokens = 0;
    }
}
