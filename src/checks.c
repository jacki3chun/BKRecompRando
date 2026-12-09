// Location checks: each hook sends the Archipelago location for something the player collected.
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

// Jiggy collected (core2/ba/marker.c): jiggyscore_setCollected(id, TRUE), then +1 Jiggy.
RECOMP_HOOK("jiggyscore_setCollected") void on_jiggy_collected(s32 jiggy_id, s32 val) {
    if (!val || !rando_connected()) {
        return;
    }
    rando_send_location(AP_LOC_JIGGY(jiggy_id));
    rando_suppress_next_gain(ITEM_26_JIGGY_TOTAL);
}

// Mumbo Token collected (core2/code_59A80.c): mumboscore_set(id, TRUE), then +1 token.
RECOMP_HOOK("mumboscore_set") void on_mumbo_token_collected(s32 token_id, s32 val) {
    if (!val || !rando_connected()) {
        return;
    }
    rando_send_location(AP_LOC_MUMBO_TOKEN(token_id));
    rando_suppress_next_gain(ITEM_1C_MUMBO_TOKEN);
}

// Empty Honeycomb collected (core2/ba/marker.c): honeycombscore_set(id, 1), then +1 piece.
RECOMP_HOOK("honeycombscore_set") void on_honeycomb_collected(s32 honeycomb_id, s32 val) {
    if (!val || !rando_connected()) {
        return;
    }
    rando_send_location(AP_LOC_HONEYCOMB(honeycomb_id));
    rando_suppress_next_gain(ITEM_13_EMPTY_HONEYCOMB);
}

// Jinjo collected (core2/ch/jinjo.c). The Jinjo still counts toward the level's Jinjo Jiggy,
// so only the location is sent. Collecting one again later just resends an already-checked location.
RECOMP_HOOK("__chJinjo_802CDBA8") void on_jinjo_collected(ActorMarker* marker, ActorMarker* other) {
    if (!rando_connected()) {
        return;
    }
    rando_send_location(AP_LOC_JINJO(level_get(), marker->id));
}

// Music note collected (patched by Banjo: Recompiled for note saving). Location IDs are 0x01,
// the map, and the low 16 bits of x + y + z of the note's position (confirmed against two notes:
// MM Slope to Ticker's Tower Note 9 and MM Mumbo Slope Middle Left Platform Note 2).
// Dynamic notes (actors) and 3D props aren't randomized.
RECOMP_HOOK("__baMarker_resolveMusicNoteCollision") void on_note_collected(Prop* prop) {
    s32 sum;

    if (!rando_connected() || prop->is_actor || prop->is_3d) {
        return;
    }
    sum = prop->unk4[0] + prop->unk4[1] + prop->unk4[2];
    rando_send_location(AP_LOC_NOTE(map_get(), sum));
}
