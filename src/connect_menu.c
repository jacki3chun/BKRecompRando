// In-game Archipelago connection screen, shown over the title screen at startup.
#include "apcommon.h"
#include "recompui.h"
#include "recomputils.h"
#include "recompconfig.h"

static RecompuiContext context;
static RecompuiResource server_input;
static RecompuiResource slot_input;
static RecompuiResource password_input;
static RecompuiResource status_label;
static RecompuiResource connect_button;
static bool created = FALSE;
static bool shown = FALSE;

// Button presses only record a request; the per-frame update (rando.c) acts on it.
// UI callbacks run with this screen's context already open, so they must not open it
// again (connect_menu_set_status) or call into the game.
static ConnectMenuRequest request = CONNECT_MENU_NONE;
static char request_server[128];
static char request_slot[64];
static char request_password[128];

static void copy_input(RecompuiResource input, char* dst, u32 size) {
    char* text = recompui_get_input_text(input);
    u32 i = 0;
    if (text != NULL) {
        for (; i + 1 < size && text[i] != '\0'; i++) {
            dst[i] = text[i];
        }
        recomp_free(text);
    }
    dst[i] = '\0';
}

static void on_connect_pressed(RecompuiResource resource, const RecompuiEventData* data, void* userdata) {
    if (data->type != UI_EVENT_CLICK) {
        return;
    }
    copy_input(server_input, request_server, sizeof(request_server));
    copy_input(slot_input, request_slot, sizeof(request_slot));
    copy_input(password_input, request_password, sizeof(request_password));
    request = CONNECT_MENU_CONNECT;
}

static void on_offline_pressed(RecompuiResource resource, const RecompuiEventData* data, void* userdata) {
    if (data->type != UI_EVENT_CLICK) {
        return;
    }
    request = CONNECT_MENU_OFFLINE;
}

ConnectMenuRequest connect_menu_take_request(const char** server, const char** slot, const char** password) {
    ConnectMenuRequest r = request;
    request = CONNECT_MENU_NONE;
    *server = request_server;
    *slot = request_slot;
    *password = request_password;
    return r;
}

static RecompuiResource add_label(RecompuiResource parent, const char* text) {
    RecompuiResource label = recompui_create_label(context, parent, text, LABELSTYLE_NORMAL);
    recompui_set_font_size(label, 28.0f, UNIT_DP);
    return label;
}

static void style_input(RecompuiResource input, const char* text) {
    recompui_set_font_size(input, 28.0f, UNIT_DP);
    recompui_set_input_text(input, text);
    recompui_set_margin_top(input, 8.0f, UNIT_DP);
    recompui_set_margin_bottom(input, 20.0f, UNIT_DP);
    recompui_set_min_width(input, 520.0f, UNIT_DP);
}

static void create_menu(void) {
    RecompuiColor backdrop = { 0, 0, 0, 140 };
    RecompuiColor panel = { 8, 7, 13, 230 };
    RecompuiColor border = { 255, 255, 255, 180 };

    // Prefill with what was used last time (apconnect.txt next to the default save file).
    // The glue always fills all three, with its own defaults when there is no file yet.
    // (No initializers: zero-filling an array makes clang emit memset, which mods can't link.)
    static char address[128];
    static char slot[64];
    static char password[128];
    unsigned char* save_path = recomp_get_save_file_path();
    rando_get_saved_apconnect(save_path, address, slot, password);
    recomp_free(save_path);

    context = recompui_create_context();
    // Mod contexts don't take input by default (so overlays don't block the game);
    // without these the buttons and text fields never receive clicks or keys.
    recompui_set_context_captures_input(context, TRUE);
    recompui_set_context_captures_mouse(context, TRUE);
    recompui_open_context(context);

    RecompuiResource root = recompui_context_root(context);
    recompui_set_position(root, POSITION_ABSOLUTE);
    recompui_set_top(root, 0, UNIT_DP);
    recompui_set_right(root, 0, UNIT_DP);
    recompui_set_bottom(root, 0, UNIT_DP);
    recompui_set_left(root, 0, UNIT_DP);
    recompui_set_width_auto(root);
    recompui_set_height_auto(root);
    recompui_set_background_color(root, &backdrop);
    recompui_set_flex_direction(root, FLEX_DIRECTION_COLUMN);
    recompui_set_justify_content(root, JUSTIFY_CONTENT_CENTER);
    recompui_set_align_items(root, ALIGN_ITEMS_CENTER);

    RecompuiResource box = recompui_create_element(context, root);
    recompui_set_display(box, DISPLAY_FLEX);
    recompui_set_flex_direction(box, FLEX_DIRECTION_COLUMN);
    recompui_set_padding(box, 24.0f, UNIT_DP);
    recompui_set_border_width(box, 4.0f, UNIT_DP);
    recompui_set_border_radius(box, 16.0f, UNIT_DP);
    recompui_set_border_color(box, &border);
    recompui_set_background_color(box, &panel);

    RecompuiResource title = recompui_create_label(context, box, "Archipelago", LABELSTYLE_LARGE);
    recompui_set_margin_bottom(title, 20.0f, UNIT_DP);

    add_label(box, "Server Address:Port");
    server_input = recompui_create_textinput(context, box);
    style_input(server_input, address);

    add_label(box, "Slot Name");
    slot_input = recompui_create_textinput(context, box);
    style_input(slot_input, slot);

    add_label(box, "Password");
    password_input = recompui_create_passwordinput(context, box);
    style_input(password_input, password);

    status_label = recompui_create_label(context, box, "Not connected", LABELSTYLE_SMALL);
    recompui_set_margin_bottom(status_label, 16.0f, UNIT_DP);

    RecompuiResource buttons = recompui_create_element(context, box);
    recompui_set_display(buttons, DISPLAY_FLEX);
    recompui_set_flex_direction(buttons, FLEX_DIRECTION_ROW);
    recompui_set_justify_content(buttons, JUSTIFY_CONTENT_SPACE_BETWEEN);
    recompui_set_gap(buttons, 16.0f, UNIT_DP);

    connect_button = recompui_create_button(context, buttons, "Connect", BUTTONSTYLE_PRIMARY);
    recompui_register_callback(connect_button, on_connect_pressed, NULL);

    RecompuiResource offline_button = recompui_create_button(context, buttons, "Play Offline", BUTTONSTYLE_SECONDARY);
    recompui_register_callback(offline_button, on_offline_pressed, NULL);

    recompui_close_context(context);
    created = TRUE;
}

void connect_menu_show(void) {
    if (!created) {
        create_menu();
    }
    if (!shown) {
        recompui_show_context(context);
        shown = TRUE;
    }
}

void connect_menu_hide(void) {
    if (created && shown) {
        recompui_hide_context(context);
        shown = FALSE;
    }
}

void connect_menu_set_status(const char* text) {
    if (!created) {
        return;
    }
    recompui_open_context(context);
    recompui_set_text(status_label, text);
    recompui_close_context(context);
}
