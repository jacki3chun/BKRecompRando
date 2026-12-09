// On-screen notifications: items received, checks found or sent, and other messages.
// Based on the Majora's Mask randomizer's notifications (MMRecompRando src/notifications.c),
// which built on ProxySaw's Notifications mod.
#include "apcommon.h"
#include "recompui.h"
#include "recomputils.h"
#include "recompconfig.h"

#define MAX_NOTIFICATIONS 6
// mainLoop runs at the game's frame rate; durations are in frames at 30 per second.
#define NOTIFY_FRAMES(seconds) (30 * (seconds))
// Duration and corner come from the mod's settings (mod.toml config_options).
#define NOTIFY_DURATION NOTIFY_FRAMES((s32)recomp_get_config_double("notification_duration"))
#define NOTIFY_FADE NOTIFY_FRAMES(1)
#define NOTIFY_WIDTH 760.0f
#define NOTIFY_FONT_SIZE 30.0f
#define NOTIFY_PADDING 12.0f
#define NAME_SIZE 256

static RecompuiContext notify_context;
static bool notify_ready = FALSE;
static RecompuiResource notify_container;

static RecompuiColor notify_bg = { 0, 0, 0, 204 };
static RecompuiColor text_color = { 255, 255, 255, 255 };
static RecompuiColor item_color = { 175, 153, 239, 255 };
static RecompuiColor player_color = { 0, 255, 127, 255 };

typedef struct {
    RecompuiResource element;
    s32 frames_left;
} Notification;

static Notification notifications[MAX_NOTIFICATIONS];
static s32 notify_head = 0;
static s32 notify_count = 0;

static char name_a[NAME_SIZE];
static char name_b[NAME_SIZE];

static void notify_init(void) {
    RecompuiResource root;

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

    // Newest at the bottom, stacked in the bottom-left corner.
    notify_container = recompui_create_element(notify_context, root);
    recompui_set_height(notify_container, 100.0f, UNIT_PERCENT);
    recompui_set_flex_grow(notify_container, 1.0f);
    recompui_set_display(notify_container, DISPLAY_FLEX);
    recompui_set_flex_direction(notify_container, FLEX_DIRECTION_COLUMN);
    recompui_set_justify_content(notify_container, JUSTIFY_CONTENT_FLEX_END);
    recompui_set_align_items(notify_container, ALIGN_ITEMS_STRETCH);
    recompui_set_gap(notify_container, 12.0f, UNIT_DP);

    recompui_close_context(notify_context);
    recompui_show_context(notify_context);
    notify_ready = TRUE;
}

// Moves the stack to the corner chosen in the mod's settings: 0 bottom left, 1 top left,
// 2 bottom right, 3 top right.
static u32 applied_position = 0xFFFFFFFF;

static void apply_position(void) {
    u32 position = (u32)recomp_get_config_u32("notification_position");
    if (position == applied_position) {
        return;
    }
    applied_position = position;
    recompui_open_context(notify_context);
    recompui_set_justify_content(notify_container,
        (position == 1 || position == 3) ? JUSTIFY_CONTENT_FLEX_START : JUSTIFY_CONTENT_FLEX_END);
    recompui_close_context(notify_context);
}

// Fades and removes expired notifications. Called once per frame.
void notify_update(void) {
    s32 i;

    if (!notify_ready) {
        notify_init();
        return;
    }
    apply_position();
    if (notify_count == 0) {
        return;
    }
    recompui_open_context(notify_context);
    for (i = 0; i < notify_count; i++) {
        Notification* n = &notifications[(notify_head + i) % MAX_NOTIFICATIONS];
        n->frames_left--;
        if (n->frames_left < NOTIFY_FADE && n->frames_left > 0) {
            recompui_set_opacity(n->element, (float)n->frames_left / NOTIFY_FADE);
        }
    }
    // Notifications expire oldest first.
    while (notify_count > 0 && notifications[notify_head].frames_left <= 0) {
        recompui_destroy_element(notify_container, notifications[notify_head].element);
        notify_head = (notify_head + 1) % MAX_NOTIFICATIONS;
        notify_count--;
    }
    recompui_close_context(notify_context);
}

// Shows one notification built from up to four text pieces, each in its own color (NULL pieces
// are skipped). Labels are block elements and RmlUi doesn't size boxes to their text, so the
// pieces sit side by side in a flex row and the box width is estimated from the text length.
#define NOTIFY_CHAR_WIDTH (NOTIFY_FONT_SIZE * 0.62f)
#define NOTIFY_GAP 10.0f

static s32 text_length(const char* text) {
    s32 len = 0;
    while (text[len] != '\0') {
        len++;
    }
    return len;
}

static void notify_pieces(const char* t0, RecompuiColor* c0, const char* t1, RecompuiColor* c1,
                          const char* t2, RecompuiColor* c2, const char* t3, RecompuiColor* c3) {
    const char* texts[4];
    RecompuiColor* colors[4];
    RecompuiResource row;
    RecompuiResource box;
    Notification* n;
    s32 i;
    s32 chars = 0;
    s32 pieces = 0;
    float width;

    if (!notify_ready) {
        notify_init();
    }
    texts[0] = t0; texts[1] = t1; texts[2] = t2; texts[3] = t3;
    colors[0] = c0; colors[1] = c1; colors[2] = c2; colors[3] = c3;
    for (i = 0; i < 4; i++) {
        if (texts[i] != NULL) {
            chars += text_length(texts[i]);
            pieces++;
        }
    }
    width = chars * NOTIFY_CHAR_WIDTH + (pieces - 1) * NOTIFY_GAP + NOTIFY_PADDING * 3.0f;

    recompui_open_context(notify_context);
    if (notify_count == MAX_NOTIFICATIONS) {
        recompui_destroy_element(notify_container, notifications[notify_head].element);
        notify_head = (notify_head + 1) % MAX_NOTIFICATIONS;
        notify_count--;
    }

    row = recompui_create_element(notify_context, notify_container);
    // The row spans the screen and places the box at the left or right edge.
    recompui_set_display(row, DISPLAY_FLEX);
    recompui_set_flex_direction(row, FLEX_DIRECTION_ROW);
    recompui_set_justify_content(row, applied_position >= 2 ? JUSTIFY_CONTENT_FLEX_END : JUSTIFY_CONTENT_FLEX_START);
    recompui_set_width(row, 100.0f, UNIT_PERCENT);
    recompui_set_flex_shrink(row, 0.0f);

    box = recompui_create_element(notify_context, row);
    recompui_set_display(box, DISPLAY_FLEX);
    recompui_set_flex_direction(box, FLEX_DIRECTION_ROW);
    recompui_set_align_items(box, ALIGN_ITEMS_CENTER);
    recompui_set_gap(box, NOTIFY_GAP, UNIT_DP);
    recompui_set_width(box, width, UNIT_DP);
    recompui_set_max_width(box, 90.0f, UNIT_PERCENT);
    recompui_set_flex_shrink(box, 0.0f);
    recompui_set_padding(box, NOTIFY_PADDING, UNIT_DP);
    recompui_set_padding_left(box, NOTIFY_PADDING * 1.5f, UNIT_DP);
    recompui_set_border_radius(box, 12.0f, UNIT_DP);
    recompui_set_background_color(box, &notify_bg);

    for (i = 0; i < 4; i++) {
        if (texts[i] != NULL) {
            RecompuiResource label = recompui_create_label(notify_context, box, texts[i], LABELSTYLE_NORMAL);
            recompui_set_font_size(label, NOTIFY_FONT_SIZE, UNIT_DP);
            recompui_set_color(label, colors[i]);
        }
    }

    n = &notifications[(notify_head + notify_count) % MAX_NOTIFICATIONS];
    n->element = row;
    n->frames_left = NOTIFY_DURATION;
    notify_count++;
    recompui_close_context(notify_context);
}

void notify_message(const char* text) {
    notify_pieces(text, &text_color, NULL, NULL, NULL, NULL, NULL, NULL);
}

// "<prefix><highlighted>", e.g. "Unlocked Treasure Trove Cove".
void notify_highlight(const char* prefix, const char* highlighted) {
    notify_pieces(prefix, &text_color, highlighted, &item_color, NULL, NULL, NULL, NULL);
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
        notify_pieces("You found", &text_color, name_a, &item_color, NULL, NULL, NULL, NULL);
    } else {
        rando_get_location_item_player(location, name_b);
        notify_pieces("You sent", &text_color, name_a, &item_color, "to", &text_color, name_b, &player_color);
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
    notify_pieces("You got", &text_color, name_a, &item_color, "from", &text_color, name_b, &player_color);
}

// Sends a check once: announces what it held if it wasn't already checked.
void rando_check(u32 location) {
    if (!rando_connected() || !rando_location_exists(location) || rando_location_is_checked(location)) {
        return;
    }
    rando_send_location(location);
    notify_location_sent(location);
}
