#ifndef __APCOMMON_H__
#define __APCOMMON_H__

#include "modding.h"
#include "PR/ultratypes.h"
#include "bool.h"
#include "enums.h"

// ---- APCpp glue (RecompRando/RecompRandoGlue), shipped as APCpp-Glue.dll ----
RECOMP_IMPORT(".", void rando_init(const char* game, const char* address, const char* player_name, const char* password));
RECOMP_IMPORT(".", bool rando_is_connected(void));
RECOMP_IMPORT(".", bool rando_connect_failed(void));
RECOMP_IMPORT(".", bool rando_is_scouted(void));
RECOMP_IMPORT(".", void rando_queue_scouts_all(void));
RECOMP_IMPORT(".", void rando_send_queued_scouts(u32 hint));
RECOMP_IMPORT(".", u32 rando_get_items_size(void));
RECOMP_IMPORT(".", u32 rando_get_item(u32 items_i));
RECOMP_IMPORT(".", void rando_send_location(u32 location_id));
RECOMP_IMPORT(".", bool rando_location_is_checked(u32 location_id));
RECOMP_IMPORT(".", bool rando_location_exists(u32 location_id));
RECOMP_IMPORT(".", void rando_get_slotdata_string(const char* key, char* out_str));
RECOMP_IMPORT(".", void rando_get_location_item_name(u32 location_id, char* out_str));
RECOMP_IMPORT(".", void rando_get_location_item_player(u32 location_id, char* out_str));
RECOMP_IMPORT(".", s32 rando_get_location_item_player_id(u32 location_id));
RECOMP_IMPORT(".", u32 rando_get_own_slot_id(void));
RECOMP_IMPORT(".", s32 rando_get_item_location(u32 items_i));
RECOMP_IMPORT(".", u32 rando_get_sending_player(u32 items_i));
RECOMP_IMPORT(".", void rando_get_item_name_from_id(u32 item_id, char* out_str));
RECOMP_IMPORT(".", void rando_get_sending_player_name(u32 items_i, char* out_str));
RECOMP_IMPORT(".", u32 rando_get_datastorage_u32_sync(const char* key));
RECOMP_IMPORT(".", void rando_set_datastorage_u32_sync(const char* key, u32 value));
// Sends the value without waiting for the server's reply. The sync one spins until the reply comes,
// freezing the game for a network round trip: never call it per frame or per item.
RECOMP_IMPORT(".", void rando_set_datastorage_u32_async(const char* key, u32 value));
RECOMP_IMPORT(".", void rando_complete_goal(void));
RECOMP_IMPORT(".", u32 rando_get_seed_name(char* seed_name_out, u32 buffer_size));
RECOMP_IMPORT(".", void rando_get_own_slot_name(char* out_str));
RECOMP_IMPORT(".", void rando_get_saved_apconnect(unsigned char* save_path, char* address, char* player_name, char* password));
RECOMP_IMPORT(".", void rando_set_saved_apconnect(unsigned char* save_path, char* address, char* player_name, char* password));

// ---- Archipelago IDs, from Archipelago-BK/worlds/banjo_kazooie ----
// Location IDs: the top byte is the category, the rest is the game's own ID (bk-decomp enums.h).
#define AP_LOC_JIGGY(jiggy_id)          ((u32)(jiggy_id))
#define AP_LOC_NOTE(map, xyz_sum)       (0x01000000u | (((u32)(map) & 0xFF) << 16) | ((u32)(u16)(xyz_sum)))
#define AP_LOC_HONEYCOMB(honeycomb_id)  (0x02000000u | (u32)(honeycomb_id))
#define AP_LOC_MUMBO_TOKEN(token_id)    (0x03000000u | (u32)(token_id))
// Bottles molehills: the ability (enum ability_e) taught there.
#define AP_LOC_MOVE(ability)            (0x04000000u | ((u32)(ability) & 0xFF))
#define AP_LOC_JINJO(level, marker_id)  (0x06000000u | (((u32)(level) & 0xFF) << 8) | ((u32)(marker_id) & 0xFF))

#define AP_ITEM_JIGGY               0x0001FBE2
#define AP_ITEM_JIGGY_FILLER        0xFF01FBE2
#define AP_ITEM_MUMBO_TOKEN         0x0001FBE3
#define AP_ITEM_MUMBO_TOKEN_FILLER  0xFF01FBE3
#define AP_ITEM_NOTE                0x0001FBE4
#define AP_ITEM_NOTE_FILLER         0xFF01FBE4
// Filler: each adds what its name says, as the pickups in the game do (the game caps the counts).
#define AP_ITEM_HEALTH_REFILL       0x0001FBF1  // "Honeycomb": one health
#define AP_ITEM_EGG_REFILL          0x0001FBF2
#define AP_ITEM_RED_FEATHER_REFILL  0x0001FBF3
#define AP_ITEM_GOLD_FEATHER_REFILL 0x0001FBF4
#define AP_ITEM_EXTRA_LIFE          0x0001FBF5
#define AP_ITEM_EMPTY_HONEYCOMB     0x0001FBE5
// Moves: 0x04000000 | enum ability_e (0x13 is the apworld's "Talon Trot Speed Only").
#define AP_ITEM_IS_MOVE(id)         (((id) & 0xFFFFFF00u) == 0x04000000u && ((id) & 0xFF) <= 0x12)

// ---- Base game functions (not declared in the decomp headers) ----
s32 item_getCount(enum item_e item);
void item_set(s32 item, s32 val);
s32 item_adjustByDiffWithHud(enum item_e item, s32 diff);
s32 getGameMode(void);
enum map_e map_get(void);
void levelSpecificFlags_set(s32 index, s32 set);
bool levelSpecificFlags_get(s32 index);
s32 gameSelect_getGameNumber(void);
s32 item_adjustByDiff(enum item_e item, s32 diff, s32 no_hud);
bool fileProgressFlag_get(enum file_progress_e index);
s32 itemscore_noteScores_get(enum level_e lvl_id);
void gcpausemenu_80314AC8(s32 arg0);
s32 level_get(void);

// ---- Connection screen (connect_menu.c) ----
typedef enum {
    CONNECT_MENU_NONE,
    CONNECT_MENU_CONNECT,
    CONNECT_MENU_OFFLINE,
} ConnectMenuRequest;

void connect_menu_show(void);
void connect_menu_hide(void);
void connect_menu_set_status(const char* text);
// Returns and clears the last button press; the strings stay valid until the next press.
ConnectMenuRequest connect_menu_take_request(const char** server, const char** slot, const char** password);

// ---- Shared mod state ----
bool rando_connected(void);
bool rando_in_gameplay(void);
bool rando_in_demo_playback(void);
bool rando_connection_busy(void);
void rando_connect(const char* server, const char* slot, const char* password);
void rando_play_offline(void);

// ---- Items (items.c) ----
void rando_give_item(u32 item_id);
void rando_items_recount(u32 handled);
void rando_items_forget_file(void);
void rando_jiggies_update(void);
void rando_suppress_next_gain(enum item_e item);
void rando_suppress_update(void);

// Score lookups (bk-decomp) and the sprite prop asset lookup used to recognize notes.
u32 jiggyscore_isCollected(enum jiggy_e id);
bool honeycombscore_get(enum honeycomb_e id);
bool mumboscore_get(enum mumbotoken_e id);
struct sprite_prop_s;
void func_8032DE78(void* sprite_prop, enum asset_e* asset_out);

// resync.c
void rando_resync_saved_checks(void);
void rando_queue_note_location(u32 location);
void rando_flush_note_queue(void);

bool gameFile_isNotEmpty(s32 game);

// moves.c
void rando_moves_receive(u32 ability);
void rando_moves_clear_received(void);
void rando_moves_reset_taught(void);
void rando_moves_update(void);

// notify.c
void notify_update(void);
void notify_message(const char* text);
// Up to four pieces side by side, colored white, purple, white, green; NULL pieces are skipped.
void notify_pieces(const char* t0, const char* t1, const char* t2, const char* t3);
void notify_highlight(const char* prefix, const char* highlighted);
void notify_count_message(const char* prefix, u32 count, const char* suffix);
void notify_item_received(u32 index);
// Sends a check if it exists and isn't checked yet, and announces what it held.
void rando_check(u32 location);

// goal.c
void rando_settings_load(void);
bool rando_moves_randomized(void);
bool rando_death_link_enabled(void);

// deathlink.c
void rando_deathlink_update(void);
void rando_goal_gruntilda_defeated(void);
void rando_goal_jinjo_rescued(void);
void rando_goal_update(void);
u32 rando_slot_u32(const char* key, u32 fallback);
u32 rando_jiggies_received(void);

// jinjos.c
void rando_jinjos_settings_load(void);
bool rando_jinjosanity(void);
bool rando_jinjos_is_item(u32 id);
void rando_jinjos_clear_received(void);
void rando_jinjos_receive(u32 id);
void rando_jinjos_update(void);

// tracker.c
void rando_tracker_on_connected(const char* server, const char* slot, const char* password);

// lair.c
void rando_lair_settings_load(void);
bool rando_lair_is_open_item(u32 id);
bool rando_season_received(s32 season);  // 0 Spring .. 3 Winter
void rando_lair_clear_received(void);
void rando_lair_receive(u32 id, bool announce);
void rando_lair_update(void);
void rando_health_refresh(void);

// mumbo.c
bool rando_mumbo_is_item(u32 id);
void rando_mumbo_clear_received(void);
void rando_mumbo_receive(u32 id);
void rando_mumbo_update(void);

// sns.c
bool rando_sns_is_item(u32 id);
void rando_sns_clear_received(void);
void rando_sns_receive(u32 id);

// world_checks.c
void rando_world_checks_update(void);

#endif
