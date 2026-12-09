// Resending checks the save already has: collected while disconnected, with an older build,
// or before a crash. The glue ignores locations that are already checked or not in the seed,
// so sending everything collected is safe.
#include "apcommon.h"
#include "recomputils.h"
#include "prop.h"

#define JIGGY_ID_END      0x65
#define HONEYCOMB_ID_END  0x19
#define MUMBO_TOKEN_ID_END 0x7E  // MUMBO_TOKEN_COUNT

// Jiggies, Mumbo Tokens and Empty Honeycombs are kept in the save as collected flags.
// Called once a game file's progress is loaded.
void rando_resync_saved_checks(void) {
    s32 id;
    u32 sent = 0;

    for (id = 1; id < JIGGY_ID_END; id++) {
        if (jiggyscore_isCollected(id)) {
            rando_send_location(AP_LOC_JIGGY(id));
            sent++;
        }
    }
    for (id = 1; id < HONEYCOMB_ID_END; id++) {
        if (honeycombscore_get(id)) {
            rando_send_location(AP_LOC_HONEYCOMB(id));
            sent++;
        }
    }
    for (id = 1; id < MUMBO_TOKEN_ID_END; id++) {
        if (mumboscore_get(id)) {
            rando_send_location(AP_LOC_MUMBO_TOKEN(id));
            sent++;
        }
    }
    recomp_printf("[AP] Resynced %u collected jiggies, honeycombs and tokens\n", sent);
}

// ---- Notes ----
//
// Banjo: Recompiled saves notes by a per-map index, but note locations are identified by
// position. Collected notes stay in the map's cubes with their alive bit cleared when the cube
// loads, so after each cube loads, queue the location of every hidden note. Notes collected
// while disconnected are queued too. The queue is sent from the frame update once connected.

#define NOTE_QUEUE_SIZE 128
static u32 note_queue[NOTE_QUEUE_SIZE];
static u32 note_queue_count = 0;

void rando_queue_note_location(u32 location) {
    u32 i;
    for (i = 0; i < note_queue_count; i++) {
        if (note_queue[i] == location) {
            return;
        }
    }
    if (note_queue_count < NOTE_QUEUE_SIZE) {
        note_queue[note_queue_count++] = location;
    }
}

void rando_flush_note_queue(void) {
    u32 i;
    if (note_queue_count == 0 || !rando_connected()) {
        return;
    }
    for (i = 0; i < note_queue_count; i++) {
        rando_send_location(note_queue[i]);
    }
    note_queue_count = 0;
}

// Argument registers aren't reliable in a return hook, so remember the cube on entry.
static Cube* loading_cube = NULL;

RECOMP_HOOK("__code7AF80_initCubeFromFile") void before_cube_init(Cube* cube, void* file) {
    loading_cube = cube;
}

RECOMP_HOOK_RETURN("__code7AF80_initCubeFromFile") void after_cube_init(void) {
    Cube* cube = loading_cube;
    u32 map;
    u32 i;

    loading_cube = NULL;
    if (cube == NULL || cube->prop2Ptr == NULL) {
        return;
    }
    map = (u32)map_get();
    for (i = 0; i < cube->prop2Cnt; i++) {
        Prop* prop = &cube->prop2Ptr[i];
        enum asset_e asset;

        if (prop->is_3d || prop->is_actor) {
            continue;
        }
        func_8032DE78(&prop->spriteProp, &asset);
        // A cleared alive bit means note saving hid it as already collected.
        if (asset == ASSET_6D6_MODEL_MUSIC_NOTE && !prop->spriteProp.unk8_4) {
            rando_queue_note_location(AP_LOC_NOTE(map, prop->unk4[0] + prop->unk4[1] + prop->unk4[2]));
        }
    }
}
