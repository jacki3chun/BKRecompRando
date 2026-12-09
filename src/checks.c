// Location checks: each hook sends the Archipelago location for something the player collected.
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

// Jiggy collected (core2/ba/marker.c): jiggyscore_setCollected(id, TRUE), then +1 Jiggy.
RECOMP_HOOK("jiggyscore_setCollected") void on_jiggy_collected(s32 jiggy_id, s32 val) {
    if (!val || !rando_connected()) {
        return;
    }
    rando_check(AP_LOC_JIGGY(jiggy_id));
    rando_suppress_next_gain(ITEM_26_JIGGY_TOTAL);
}

// Mumbo Token collected (core2/code_59A80.c): mumboscore_set(id, TRUE), then +1 token.
RECOMP_HOOK("mumboscore_set") void on_mumbo_token_collected(s32 token_id, s32 val) {
    if (!val || !rando_connected()) {
        return;
    }
    rando_check(AP_LOC_MUMBO_TOKEN(token_id));
    rando_suppress_next_gain(ITEM_1C_MUMBO_TOKEN);
}

// Empty Honeycomb collected (core2/ba/marker.c): honeycombscore_set(id, 1), then +1 piece.
RECOMP_HOOK("honeycombscore_set") void on_honeycomb_collected(s32 honeycomb_id, s32 val) {
    if (!val || !rando_connected()) {
        return;
    }
    rando_check(AP_LOC_HONEYCOMB(honeycomb_id));
    rando_suppress_next_gain(ITEM_13_EMPTY_HONEYCOMB);
}

// Jinjo collected (core2/ch/jinjo.c). The Jinjo still counts toward the level's Jinjo Jiggy,
// so only the location is sent. Collecting one again later just resends an already-checked location.
RECOMP_HOOK("__chJinjo_802CDBA8") void on_jinjo_collected(ActorMarker* marker, ActorMarker* other) {
    if (!rando_connected()) {
        return;
    }
    rando_check(AP_LOC_JINJO(level_get(), marker->id));
    rando_goal_jinjo_rescued();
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
    rando_check(AP_LOC_NOTE(map_get(), sum));
}

// Gruntilda defeated (a goal requirement, see goal.c). The final boss calls this when she falls, to start the cutscene of
// her falling from the tower (MAP_87_CS_SPIRAL_MOUNTAIN_5).
RECOMP_HOOK("chfinalboss_func_8038AFB0") void on_gruntilda_defeated(void) {
    if (rando_connected()) {
        rando_goal_gruntilda_defeated();
    }
}

// While fewer than 3 Jiggy locations are collected, collecting one in the Mumbo's Mountain lobby or
// in Mumbo's Mountain shows Bottles' first-Jiggy or "collect 10" dialog (ba/marker.c). In the
// randomizer a Jiggy location rarely holds a Jiggy, so the dialog is skipped while connected.
void gcdialog_showDialog(s32 text_id, s32 arg1, f32* pos, void* marker, void* callback1, void* callback2);
void __baMarker_8028B7F4(void);
u32 player_getTransformation(void);

RECOMP_PATCH void __baMarker_8028B848(void) {
    s32 text_id = 0;

    if (rando_connected()) {
        return;
    }
    if (map_get() == MAP_69_GL_MM_LOBBY) {
        text_id = ASSET_E57_DIALOG_FIRST_JIGGY;
    } else if (map_get() == MAP_2_MM_MUMBOS_MOUNTAIN) {
        text_id = ASSET_B45_DIALOG_JIGGY_COLLECT_10;
    }
    if (text_id) {
        if (player_getTransformation() == TRANSFORM_1_BANJO) {
            __baMarker_8028B7F4();
        }
        gcdialog_showDialog(text_id, 0x2A, NULL, NULL, NULL, 0);
    }
}

// The Jiggy celebration (bs/jig.c). Same as the base game, except it skips Bottles' "how to leave
// a world" tip, which appears at a Jiggy total of 2 in Mumbo's Mountain: in the randomizer that
// total is reached at any time.
extern u8 D_8037D4B0;
extern ActorMarker* bsjig_gJiggyMarker;
void func_802B0CD8(void);
void func_8029E070(s32);
void func_80291548(void);
s32 bs_getNextState(void);
void func_8025A2FC(s32, s32);
void core1_ce60_incOrDecCounter(bool);
void baMarker_collisionOn(void);
s32 jiggyscore_total(void);
void func_8028F918(s32);
void transitionToMap(s32 map, s32 exit, s32 transition);
Actor* marker_getActor(ActorMarker* marker);
bool levelSpecificFlags_get(s32);
void func_80298A64(void);
void item_inc(s32 item);

RECOMP_PATCH void bsjig_jiggy_end(void) {
    s32 text_id = 0;
    s32 dialog_flags = 4;
    s32 jiggy_type = marker_getActor(bsjig_gJiggyMarker)->unk38_31;

    if (D_8037D4B0 == 0)
        item_inc(ITEM_E_JIGGY);

    func_802B0CD8();
    func_8029E070(0);
    func_80291548();

    if (bs_getNextState() != BS_34_JIG_NOTEDOOR) {
        func_8025A2FC(-1, 0xfa0);
        core1_ce60_incOrDecCounter(TRUE);
    }
    baMarker_collisionOn();
    if (jiggyscore_total() == 100 && fileProgressFlag_get(FILEPROG_FC_DEFEAT_GRUNTY) && bs_getNextState() != BS_34_JIG_NOTEDOOR) {
        func_8028F918(2);
        transitionToMap(MAP_95_CS_END_ALL_100, 0, 1);
    } else {
        if (jiggyscore_total() == 2 && map_get() == MAP_2_MM_MUMBOS_MOUNTAIN) {
            if (!rando_connected()) {
                text_id = 0xb51;
                dialog_flags = 0xe;
            }
        } else {
            switch (jiggy_type) {
                case 0x13:
                    text_id = 0xa16;
                    break;
                case 0x17:
                    if (!levelSpecificFlags_get(LEVEL_FLAG_0_CC_TOKEN_TOOTH_OPEN) || !levelSpecificFlags_get(LEVEL_FLAG_1_CC_JIGGY_TOOTH_OPEN))
                        text_id = 0xd2d;
                    break;
            }
        }
        if (text_id != 0) {
            gcdialog_showDialog(text_id, dialog_flags, 0, 0, 0, 0);
        }
    }
    func_80298A64();
}
