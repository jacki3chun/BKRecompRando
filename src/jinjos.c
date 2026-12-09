// Jinjosanity: Jinjos are items. The Jinjo display shows the received ones. Rescuing a Jinjo still sends its check, but a world's Jinjo
// Jiggy check is sent once all five of that world's Jinjo items have been received, and
// rescuing the fifth Jinjo in the world doesn't spawn the Jiggy.
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

// Jinjo items share the Jinjo locations' IDs: 0x06, level, marker (0x5A blue .. 0x5E yellow).
#define AP_ITEM_IS_JINJO(id) (((id) & 0xFFFF0000u) == 0x06000000u && ((id) & 0xFF) >= 0x5A && ((id) & 0xFF) <= 0x5E)

static u32 received[16];  // per level: bit n for marker 0x5A + n
static bool jinjosanity = FALSE;

// The Jinjo Jiggy of each level with Jinjos (bk-decomp JIGGY_xx_*_JINJO), indexed by level.
static const u8 jinjo_jiggy[16] = {
    0, 0x01, 0x0B, 0x15, 0x1F, 0x29, 0, 0x3D, 0x47, 0x51, 0x5B, 0, 0, 0, 0, 0,
};

void rando_jinjos_settings_load(void) {
    jinjosanity = rando_slot_u32("jinjosanity", 0) != 0;
}

bool rando_jinjosanity(void) {
    return jinjosanity;
}

bool rando_jinjos_is_item(u32 id) {
    return AP_ITEM_IS_JINJO(id);
}

void rando_jinjos_clear_received(void) {
    s32 i;
    for (i = 0; i < 16; i++) {
        received[i] = 0;
    }
}

void rando_jinjos_receive(u32 id) {
    u32 level = (id >> 8) & 0xF;
    received[level] |= 1u << ((id & 0xFF) - 0x5A);
}

// Per frame while connected and in gameplay.
void rando_jinjos_update(void) {
    s32 level;
    s32 shown;

    if (!jinjosanity) {
        return;
    }
    // The Jinjo display (HUD and pause menu) is the current world's Jinjo bits: show the
    // received ones.
    level = level_get();
    if (level > 0 && level < 16) {
        shown = (s32)(received[level] & 0x1F);
        if (item_getCount(ITEM_12_JINJOS) != shown) {
            item_set(ITEM_12_JINJOS, shown);
        }
    }
    for (level = 1; level < 16; level++) {
        if (received[level] == 0x1F && jinjo_jiggy[level] != 0) {
            rando_check(AP_LOC_JIGGY(jinjo_jiggy[level]));
            received[level] |= 0x100;  // sent this session
        }
    }
}

// A Jinjo was rescued (ch/jinjo.c). Same as the base game, except with Jinjosanity the fifth
// rescue doesn't turn into the Jinjo Jiggy.
void gcdialog_showDialog(s32 text_id, s32 arg1, f32* pos, void* marker, void* callback1, void* callback2);
void fileProgressFlag_set(enum file_progress_e index, s32 set);
void subaddie_set_state_with_direction(Actor* this, s32 state, f32 anim_start, s32 direction);
void actor_loopAnimation(Actor* this);
Actor* marker_getActor(ActorMarker* marker);
s32 __chJinjo_getMeetDialogId(s32 marker_id);

RECOMP_PATCH void __chJinjo_802CDBA8(ActorMarker* this, ActorMarker* other) {
    Actor* actorPtr = marker_getActor(this);
    ActorLocal_Jinjo* localPtr = &actorPtr->jinjo;

    if (actorPtr->state < 5) {
        if (!fileProgressFlag_get(FILEPROG_E_JINJO_TEXT)) {
            gcdialog_showDialog(__chJinjo_getMeetDialogId(actorPtr->marker->id), 4, 0, 0, 0, 0);
            fileProgressFlag_set(FILEPROG_E_JINJO_TEXT, 1);
        }
        subaddie_set_state_with_direction(actorPtr, 6, 0.0f, -1);
        // With Jinjosanity, rescuing only sends the check (checks.c): the Jinjo display follows
        // received Jinjos, and the fifth rescue doesn't turn into the Jiggy.
        if (!(rando_connected() && jinjosanity)) {
            if (item_adjustByDiffWithHud(ITEM_12_JINJOS, 1 << (this->id + 6)) == 0x1f)
                localPtr->unk4 = 1;
        }
        actor_loopAnimation(actorPtr);
        this->collidable = FALSE;
    }
}
