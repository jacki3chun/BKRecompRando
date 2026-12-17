// On-screen notifications: items received, checks found or sent, and other messages.
// Based on the Majora's Mask randomizer's notifications (MMRecompRando src/notifications.c),
// which built on ProxySaw's Notifications mod.
#include "apcommon.h"
#include "recompui.h"
#include "recomputils.h"
#include "recompconfig.h"

#define MAX_NOTIFICATIONS 6
#define PIECES 4
// mainLoop runs at the game's frame rate; durations are in frames at 30 per second.
#define NOTIFY_FRAMES(seconds) (30 * (seconds))
// Duration and corner come from the mod's settings (mod.toml config_options).
#define NOTIFY_DURATION NOTIFY_FRAMES((s32)recomp_get_config_double("notification_duration"))
#define NOTIFY_FONT_SIZE 30.0f
#define NOTIFY_LINE_HEIGHT 44.0f
#define NOTIFY_PADDING 9.0f
#define NAME_SIZE 256

// Thread safety: the port lays out and draws the UI on its render thread without taking the
// context lock that mods hold. Creating, deleting or restyling elements while a popup is on
// screen can therefore race with the draw and crash the game (RmlUi access violations, reported
// on Note pickups, which send many popups in a row). recompui_set_text is the one change that is
// queued and applied on the render thread, so the popups are a fixed set of labels built once,
// before the context is shown, and afterwards only their text changes. An empty label has no
// height, so it draws nothing.
static RecompuiContext notify_context;
static bool notify_ready = FALSE;
static RecompuiResource notify_container;
static RecompuiResource rows[MAX_NOTIFICATIONS];
static RecompuiResource labels[MAX_NOTIFICATIONS][PIECES];

static RecompuiColor notify_bg = { 0, 0, 0, 204 };
// Piece colors by position: "You sent" <item> "to" <player>.
static RecompuiColor piece_colors[PIECES] = {
    { 255, 255, 255, 255 },
    { 175, 153, 239, 255 },
    { 255, 255, 255, 255 },
    { 0, 255, 127, 255 },
};

typedef struct {
    char text[PIECES][NAME_SIZE];
    s32 frames_left;
} Notification;

// Oldest first: notifications[(notify_head + i) % MAX_NOTIFICATIONS] for i < notify_count.
static Notification notifications[MAX_NOTIFICATIONS];
static s32 notify_head = 0;
static s32 notify_count = 0;

static char name_a[NAME_SIZE];
static char name_b[NAME_SIZE];

// Corner from the mod's settings: 0 bottom left, 1 top left, 2 bottom right, 3 top right.
static u32 applied_position = 0xFFFFFFFF;

static bool position_is_top(void) {
    return applied_position == 1 || applied_position == 3;
}

// Call with the context open.
static void set_alignment(void) {
    s32 r;
    recompui_set_justify_content(notify_container,
        position_is_top() ? JUSTIFY_CONTENT_FLEX_START : JUSTIFY_CONTENT_FLEX_END);
    for (r = 0; r < MAX_NOTIFICATIONS; r++) {
        recompui_set_justify_content(rows[r],
            applied_position >= 2 ? JUSTIFY_CONTENT_FLEX_END : JUSTIFY_CONTENT_FLEX_START);
    }
}

static void notify_init(void) {
    RecompuiResource root;
    s32 r;
    s32 p;

    notify_context = recompui_create_context();
    recompui_set_context_captures_input(notify_context, FALSE);
    recompui_set_context_captures_mouse(notify_context, FALSE);
    recompui_open_context(notify_context);

    root = recompui_context_root(notify_context);
    recompui_set_position(root, POSITION_ABSOLUTE);
    recompui_set_top(root, 0, UNIT_DP);
    recompui_set_right(root, 0, UNIT_DP);
    recompui_set_bottom(root, 0, UNIT_DP);
    recompui_set_left(root, 0, UNIT_DP);
    recompui_set_width_auto(root);
    recompui_set_height_auto(root);
    recompui_set_padding(root, 32.0f, UNIT_DP);
    recompui_set_flex_direction(root, FLEX_DIRECTION_COLUMN);

    notify_container = recompui_create_element(notify_context, root);
    recompui_set_height(notify_container, 100.0f, UNIT_PERCENT);
    recompui_set_flex_grow(notify_container, 1.0f);
    recompui_set_display(notify_container, DISPLAY_FLEX);
    recompui_set_flex_direction(notify_container, FLEX_DIRECTION_COLUMN);
    recompui_set_align_items(notify_container, ALIGN_ITEMS_STRETCH);
    recompui_set_gap(notify_container, 12.0f, UNIT_DP);

    for (r = 0; r < MAX_NOTIFICATIONS; r++) {
        // A row spans the screen and places its pieces at the left or right edge. Pieces keep
        // their own height (no stretch), so the empty ones stay invisible.
        rows[r] = recompui_create_element(notify_context, notify_container);
        recompui_set_display(rows[r], DISPLAY_FLEX);
        recompui_set_flex_direction(rows[r], FLEX_DIRECTION_ROW);
        recompui_set_align_items(rows[r], ALIGN_ITEMS_FLEX_START);
        recompui_set_width(rows[r], 100.0f, UNIT_PERCENT);
        recompui_set_flex_shrink(rows[r], 0.0f);
        for (p = 0; p < PIECES; p++) {
            RecompuiResource label = recompui_create_label(notify_context, rows[r], "", LABELSTYLE_NORMAL);
            recompui_set_font_size(label, NOTIFY_FONT_SIZE, UNIT_DP);
            recompui_set_line_height(label, NOTIFY_LINE_HEIGHT, UNIT_DP);
            recompui_set_color(label, &piece_colors[p]);
            recompui_set_background_color(label, &notify_bg);
            recompui_set_padding_left(label, NOTIFY_PADDING, UNIT_DP);
            recompui_set_padding_right(label, NOTIFY_PADDING, UNIT_DP);
            recompui_set_flex_shrink(label, 0.0f);
            labels[r][p] = label;
        }
    }

    applied_position = (u32)recomp_get_config_u32("notification_position");
    set_alignment();

    recompui_close_context(notify_context);
    recompui_show_context(notify_context);
    notify_ready = TRUE;
}

// Writes every label's text from the notification list. Only queued text changes, so it's safe
// while the popups are on screen.
static void render_notifications(void) {
    s32 r;
    s32 p;
    // Bottom corners fill the last rows, so the newest sits at the bottom; top corners fill the first.
    s32 first_row = position_is_top() ? 0 : MAX_NOTIFICATIONS - notify_count;

    recompui_open_context(notify_context);
    for (r = 0; r < MAX_NOTIFICATIONS; r++) {
        s32 i = r - first_row;
        Notification* n = NULL;
        if (i >= 0 && i < notify_count) {
            n = &notifications[(notify_head + i) % MAX_NOTIFICATIONS];
        }
        for (p = 0; p < PIECES; p++) {
            recompui_set_text(labels[r][p], n != NULL ? n->text[p] : "");
        }
    }
    recompui_close_context(notify_context);
}

// Follows a change of corner in the mod's settings. Changing the layout is a style change, which
// isn't queued, so it only happens when the setting changes and never per popup.
static void apply_position(void) {
    u32 position = (u32)recomp_get_config_u32("notification_position");
    if (position == applied_position) {
        return;
    }
    applied_position = position;
    recompui_open_context(notify_context);
    set_alignment();
    recompui_close_context(notify_context);
    render_notifications();
}

// Removes expired notifications. Called once per frame.
void notify_update(void) {
    s32 i;
    bool changed = FALSE;

    if (!notify_ready) {
        notify_init();
        return;
    }
    apply_position();
    for (i = 0; i < notify_count; i++) {
        notifications[(notify_head + i) % MAX_NOTIFICATIONS].frames_left--;
    }
    // Notifications expire oldest first.
    while (notify_count > 0 && notifications[notify_head].frames_left <= 0) {
        notify_head = (notify_head + 1) % MAX_NOTIFICATIONS;
        notify_count--;
        changed = TRUE;
    }
    if (changed) {
        render_notifications();
    }
}

static void copy_piece(char* dst, const char* src) {
    s32 i = 0;
    if (src != NULL) {
        while (src[i] != '\0' && i < NAME_SIZE - 1) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

// Shows one notification built from up to four text pieces, colored by position (NULL pieces
// are left empty). The oldest one makes room when all are in use.
void notify_pieces(const char* t0, const char* t1, const char* t2, const char* t3) {
    Notification* n;

    if (!notify_ready) {
        notify_init();
    }
    if (notify_count == MAX_NOTIFICATIONS) {
        notify_head = (notify_head + 1) % MAX_NOTIFICATIONS;
        notify_count--;
    }
    n = &notifications[(notify_head + notify_count) % MAX_NOTIFICATIONS];
    copy_piece(n->text[0], t0);
    copy_piece(n->text[1], t1);
    copy_piece(n->text[2], t2);
    copy_piece(n->text[3], t3);
    n->frames_left = NOTIFY_DURATION;
    notify_count++;
    render_notifications();
}

void notify_message(const char* text) {
    notify_pieces(text, NULL, NULL, NULL);
}

// "<prefix><highlighted>", e.g. "Unlocked Treasure Trove Cove".
void notify_highlight(const char* prefix, const char* highlighted) {
    notify_pieces(prefix, highlighted, NULL, NULL);
}

// "<prefix><count><suffix>", e.g. "Received 41 items" (mods have no sprintf).
void notify_count_message(const char* prefix, u32 count, const char* suffix) {
    char digits[12];
    s32 len = 0;
    s32 pos = 0;
    s32 i;

    do {
        digits[len++] = (char)('0' + count % 10);
        count /= 10;
    } while (count > 0 && len < 11);
    for (i = 0; prefix[i] != '\0' && pos < NAME_SIZE - 1; i++) {
        name_a[pos++] = prefix[i];
    }
    while (len > 0 && pos < NAME_SIZE - 1) {
        name_a[pos++] = digits[--len];
    }
    for (i = 0; suffix[i] != '\0' && pos < NAME_SIZE - 1; i++) {
        name_a[pos++] = suffix[i];
    }
    name_a[pos] = '\0';
    notify_message(name_a);
}

// A check was just sent: say what it held and who it's for.
static bool is_note_name(const char* name) {
    return name[0] == 'N' && name[1] == 'o' && name[2] == 't' && name[3] == 'e' && (name[4] == '\0' || name[4] == ' ');
}

void notify_location_sent(u32 location) {
    if (!rando_is_scouted()) {
        return;
    }
    rando_get_location_item_name(location, name_a);
    if ((u32)rando_get_location_item_player_id(location) == rando_get_own_slot_id()) {
        // Your own Notes are too many to announce one by one.
        if (is_note_name(name_a)) {
            return;
        }
        notify_pieces("You found", name_a, NULL, NULL);
    } else {
        rando_get_location_item_player(location, name_b);
        notify_pieces("You sent", name_a, "to", name_b);
    }
}

// Received item number `index`. Items found in this game were already announced when found.
void notify_item_received(u32 index) {
    s32 location = rando_get_item_location(index);
    if (rando_get_sending_player(index) == rando_get_own_slot_id() && location > 0) {
        return;
    }
    rando_get_item_name_from_id(rando_get_item(index), name_a);
    rando_get_sending_player_name(index, name_b);
    notify_pieces("You got", name_a, "from", name_b);
}

// Sends a check once: announces what it held if it wasn't already checked.
void rando_check(u32 location) {
    if (!rando_connected() || rando_in_demo_playback() || !rando_location_exists(location) || rando_location_is_checked(location)) {
        return;
    }
    rando_send_location(location);
    notify_location_sent(location);
}
