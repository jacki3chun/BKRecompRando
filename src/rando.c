// Connection to the Archipelago server and handling of received items.
#include "apcommon.h"
#include "recomputils.h"
#include "recompconfig.h"
#include "recompui.h"

#define AP_GAME_NAME "Banjo-Kazooie"
// How many received items a game file has already applied is kept in the server's data
// storage under "bk_items_handled_g<N>" (N = game file 0-2), since each connection gets its
// own save file with three game slots.

typedef enum {
    CONN_MENU,        // Connection screen shown, waiting for the player.
    CONN_CONNECTING,  // rando_init called, waiting for the server.
    CONN_SCOUTING,    // Connected, waiting for the location scout reply.
    CONN_CONNECTED,   // Ready: checks are sent and items applied.
    CONN_OFFLINE,     // Player chose to play without Archipelago.
} ConnState;

static ConnState conn_state = CONN_MENU;
static bool menu_opened = FALSE;

// Remembered between the Connect press and the moment the connection is ready.
static char pending_server[128];
static char pending_slot[64];
static char pending_password[128];

// Index of the next received item to apply, for the game file in items_handled_game.
static s32 items_handled_game = -1;
static u32 items_handled = 0;
// Set when a game file loads: the items it hasn't applied yet arrive together.
static bool items_catching_up = FALSE;

static void copy_str(char* dst, const char* src, u32 size) {
    u32 i = 0;
    if (src != NULL) {
        for (; i + 1 < size && src[i] != '\0'; i++) {
            dst[i] = src[i];
        }
    }
    dst[i] = '\0';
}

bool rando_connection_busy(void) {
    return conn_state == CONN_CONNECTING || conn_state == CONN_SCOUTING;
}

void rando_connect(const char* server, const char* slot, const char* password) {
    copy_str(pending_server, server, sizeof(pending_server));
    copy_str(pending_slot, slot, sizeof(pending_slot));
    copy_str(pending_password, password, sizeof(pending_password));

    recomp_printf("[AP] Connecting to %s as %s\n", pending_server, pending_slot);
    connect_menu_set_status("Connecting...");
    rando_init(AP_GAME_NAME, pending_server, pending_slot, pending_password);
    conn_state = CONN_CONNECTING;
}

void rando_play_offline(void) {
    recomp_printf("[AP] Playing offline\n");
    conn_state = CONN_OFFLINE;
    connect_menu_hide();
}

// Each connection gets its own save file, named after the slot and seed, so a randomized
// playthrough never touches normal saves and every session starts from its own files.
// File select reads the game files from the save each time it opens, so switching here,
// before the player gets there, is enough.
static void switch_to_session_save(void) {
    char seed[64];
    char slot[64];
    char file_name[160];
    u32 n = 0;
    u32 i;

    rando_get_seed_name(seed, sizeof(seed));
    rando_get_own_slot_name(slot);

    const char* parts[3] = { "ap_", slot, seed };
    for (i = 0; i < 3; i++) {
        const char* p = parts[i];
        for (; *p != '\0' && n + 1 < sizeof(file_name); p++) {
            char c = *p;
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
            file_name[n++] = ok ? c : '_';
        }
        if (i == 1 && n + 1 < sizeof(file_name)) {
            file_name[n++] = '_';
        }
    }
    file_name[n] = '\0';

    recomp_printf("[AP] Using save file %s\n", file_name);
    recomp_change_save_file(file_name);
}

static void on_ready(void) {
    rando_settings_load();
    // Remember what worked, for next time (apconnect.txt next to the default save file).
    unsigned char* save_path = recomp_get_save_file_path();
    rando_set_saved_apconnect(save_path, pending_server, pending_slot, pending_password);
    recomp_free(save_path);

    switch_to_session_save();
    conn_state = CONN_CONNECTED;
    rando_tracker_on_connected(pending_server, pending_slot, pending_password);
    connect_menu_set_status("Connected");
    connect_menu_hide();
}

static void update_connection(void) {
    if (!menu_opened) {
        connect_menu_show();
        menu_opened = TRUE;
    }

    {
        const char* server;
        const char* slot;
        const char* password;
        ConnectMenuRequest request = connect_menu_take_request(&server, &slot, &password);
        if (conn_state == CONN_MENU) {
            if (request == CONNECT_MENU_CONNECT) {
                rando_connect(server, slot, password);
            } else if (request == CONNECT_MENU_OFFLINE) {
                rando_play_offline();
            }
        }
    }

    switch (conn_state) {
        case CONN_CONNECTING:
            if (rando_is_connected()) {
                // APCpp only learns which locations hold this slot's own items from a location
                // scout. Without it, items we send to ourselves are never added to the received
                // list (the server's copy is skipped to avoid duplicates). Scouting also adds the
                // items from locations checked in earlier sessions.
                recomp_printf("[AP] Connected, scouting locations\n");
                connect_menu_set_status("Connected, loading locations...");
                rando_queue_scouts_all();
                rando_send_queued_scouts(0);
                conn_state = CONN_SCOUTING;
            } else if (rando_connect_failed()) {
                recomp_printf("[AP] Connection failed\n");
                connect_menu_set_status("Could not connect. Check the address, slot name and password.");
                conn_state = CONN_MENU;
            }
            break;
        case CONN_SCOUTING:
            if (rando_is_scouted()) {
                recomp_printf("[AP] Ready\n");
                on_ready();
            }
            break;
        default:
            break;
    }
}

bool rando_connected(void) {
    return conn_state == CONN_CONNECTED;
}

// Title-screen demos and other recorded playback replay stored inputs (bk-decomp
// pfsManager_update); the port uses the same list (BanjoRecomp recomp_in_demo_playback_game_mode).
// Nothing in them is the player's: no checks, and the base game's moves so the recording plays right.
bool rando_in_demo_playback(void) {
    switch (getGameMode()) {
        case GAME_MODE_2_UNKNOWN:
        case GAME_MODE_6_FILE_PLAYBACK:
        case GAME_MODE_7_ATTRACT_DEMO:
        case GAME_MODE_8_BOTTLES_BONUS:
        case GAME_MODE_9_BANJO_AND_KAZOOIE:
        case GAME_MODE_A_SNS_PICTURE:
            return TRUE;
        default:
            return FALSE;
    }
}

// True while a save file is loaded and the player is in normal play
// (not the title, intro cutscenes, file select or attract demo).
bool rando_in_gameplay(void) {
    if (getGameMode() != GAME_MODE_3_NORMAL) {
        return FALSE;
    }
    switch (map_get()) {
        case MAP_1E_CS_START_NINTENDO:
        case MAP_1F_CS_START_RAREWARE:
        case MAP_91_FILE_SELECT:
            return FALSE;
        default:
            return TRUE;
    }
}

static void items_handled_key(char* out, s32 game) {
    const char* prefix = "bk_items_handled_g";
    u32 n = 0;
    while (prefix[n] != '\0') {
        out[n] = prefix[n];
        n++;
    }
    out[n++] = '0' + (char)game;
    out[n] = '\0';
}

static void update_received_items(void) {
    char key[32];
    s32 game = gameSelect_getGameNumber();
    u32 size;

    if (game < 0 || game > 2) {
        return;
    }
    items_handled_key(key, game);

    if (game != items_handled_game) {
        // A file that has never been saved is a new game, even on a slot used before.
        items_handled = gameFile_isNotEmpty(game) ? rando_get_datastorage_u32_sync(key) : 0;
        items_handled_game = game;
        recomp_printf("[AP] Game file %d: %u items already applied\n", game, items_handled);
        rando_items_recount(items_handled);
        rando_resync_saved_checks();
        rando_moves_reset_taught();
        items_catching_up = TRUE;
    }

    size = rando_get_items_size();
    if (items_handled >= size) {
        items_catching_up = FALSE;
        return;
    }

    // A batch at file load gets one summary instead of a notification per item.
    if (items_catching_up && size - items_handled > 1) {
        notify_count_message("Received ", size - items_handled, " items");
    } else {
        u32 i;
        for (i = items_handled; i < size; i++) {
            notify_item_received(i);
        }
    }
    items_catching_up = FALSE;

    while (items_handled < size) {
        rando_give_item(rando_get_item(items_handled));
        items_handled++;
    }
    // Async: this runs for every item received (with notesanity, every Note you find), and the sync
    // call would freeze the game until the server replies.
    rando_set_datastorage_u32_async(key, items_handled);
}

// Erasing a file starts its received items over.
RECOMP_HOOK("gameFile_clear") void on_game_file_erased(s32 game) {
    char key[32];
    if (rando_connected() && game >= 0 && game <= 2) {
        items_handled_key(key, game);
        rando_set_datastorage_u32_sync(key, 0);
    }
}

// mainLoop runs once per frame, so hooking it gives the mod a per-frame update.
RECOMP_HOOK("mainLoop") void rando_on_frame(void) {
    // Popups first: showing a UI context pulls it to the front, and the popups' layer covers the
    // whole screen. Shown after the connect menu, it sat on top and took every click meant for it.
    notify_update();
    update_connection();
    rando_suppress_update();

    // Back at file select another file (or a new game on the same slot) may be started next.
    if (map_get() == MAP_91_FILE_SELECT) {
        items_handled_game = -1;
        rando_items_forget_file();
    }
    if (rando_connected() && rando_in_gameplay()) {
        update_received_items();
        rando_jiggies_update();
        rando_flush_note_queue();
        rando_moves_update();
        rando_goal_update();
        rando_lair_update();
        rando_mumbo_update();
        rando_world_checks_update();
        rando_jinjos_update();
        rando_deathlink_update();
    }
}
