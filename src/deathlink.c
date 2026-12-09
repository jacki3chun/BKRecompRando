// Death Link: when Banjo dies, everyone linked dies; when someone linked dies, Banjo does.
// APCpp joins Death Link when the slot data has death_link set.
#include "apcommon.h"
#include "recomputils.h"

RECOMP_IMPORT(".", bool rando_get_death_link_pending(void));
RECOMP_IMPORT(".", void rando_reset_death_link_pending(void));
RECOMP_IMPORT(".", void rando_send_death_link(void));

void bs_setState(s32 state);
s32 func_802962BC(u32 arg0);       // the death (or hurt) state for Banjo's current form
bool player_is_present(void);
s32 gcdialog_hasCurrentTextId(void);

static s32 last_health = -1;
// Set while a death received from the link plays out, so it isn't sent back.
static bool dying_from_link = FALSE;

// Per frame while connected and in gameplay.
void rando_deathlink_update(void) {
    s32 health;

    if (!rando_death_link_enabled()) {
        return;
    }
    health = item_getCount(ITEM_14_HEALTH);

    // Health running out is a death, whatever caused it (enemies, drowning, falls).
    if (last_health > 0 && health == 0) {
        if (dying_from_link) {
            dying_from_link = FALSE;
        } else {
            rando_send_death_link();
            notify_message("Death sent to Death Link");
        }
    }
    last_health = health;

    // Kill Banjo the way Furnace Fun's death square does, once he can be hurt (not during
    // dialog or while he's absent from the scene).
    if (rando_get_death_link_pending() && health > 0 && player_is_present() && !gcdialog_hasCurrentTextId()) {
        rando_reset_death_link_pending();
        dying_from_link = TRUE;
        item_set(ITEM_14_HEALTH, 0);
        bs_setState(func_802962BC(0));
        notify_message("Killed by Death Link");
    }
}
