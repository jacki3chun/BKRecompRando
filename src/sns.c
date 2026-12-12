// Stop 'n' Swop: the six eggs and the Ice Key. In the base game their states are kept in the
// global save data, shared by all game files: "unlocked" (another game sent them, which makes them
// appear) and "collected". While connected, the mod answers from the multiworld instead: an item
// is unlocked once its unlock item is received, and collected once its location is checked.
// Collecting one is its check.
#include "apcommon.h"
#include "core1/sns.h"

#define AP_SNS_FIRST 0x05000001u  // Yellow, Red, Green, Blue, Pink, Cyan eggs, Ice Key (enum order)
#define AP_SNS_LAST  0x05000007u

static u32 sns_received = 0;

bool rando_sns_is_item(u32 id) {
    return id >= AP_SNS_FIRST && id <= AP_SNS_LAST;
}

void rando_sns_clear_received(void) {
    sns_received = 0;
}

void rando_sns_receive(u32 id) {
    sns_received |= 1u << (id - AP_SNS_FIRST);
}

// core1/code_1D5D0.c, with the multiworld's state while connected.
RECOMP_PATCH bool sns_get_item_state(enum StopNSwop_Item item, s32 set) {
    if (item <= SNS_ITEM_NULL || item >= SNS_ITEM_length) {
        return FALSE;
    }
    if (rando_connected()) {
        if (set == SNS_COLLECTED) {
            return rando_location_is_checked(0x05000000u | (u32)item);
        }
        return (sns_received >> (item - 1)) & 1;
    }
    switch (item) {
        case SNS_ITEM_EGG_YELLOW: return set == SNS_COLLECTED ? gSaveData.sns.cEggYellow : gSaveData.sns.uEggYellow;
        case SNS_ITEM_EGG_RED:    return set == SNS_COLLECTED ? gSaveData.sns.cEggRed    : gSaveData.sns.uEggRed;
        case SNS_ITEM_EGG_GREEN:  return set == SNS_COLLECTED ? gSaveData.sns.cEggGreen  : gSaveData.sns.uEggGreen;
        case SNS_ITEM_EGG_BLUE:   return set == SNS_COLLECTED ? gSaveData.sns.cEggBlue   : gSaveData.sns.uEggBlue;
        case SNS_ITEM_EGG_PINK:   return set == SNS_COLLECTED ? gSaveData.sns.cEggPink   : gSaveData.sns.uEggPink;
        case SNS_ITEM_EGG_CYAN:   return set == SNS_COLLECTED ? gSaveData.sns.cEggCyan   : gSaveData.sns.uEggCyan;
        case SNS_ITEM_ICE_KEY:    return set == SNS_COLLECTED ? gSaveData.sns.cIceKey    : gSaveData.sns.uIceKey;
        default:                  return FALSE;
    }
}

// Picking up an egg or the Ice Key (ba/marker.c).
RECOMP_HOOK("sns_set_item_and_update_payload") void on_sns_set(enum StopNSwop_Item item, s32 set, s32 state) {
    if (rando_connected() && set == SNS_COLLECTED && state && item > SNS_ITEM_NULL && item < SNS_ITEM_length) {
        rando_check(0x05000000u | (u32)item);
    }
}
