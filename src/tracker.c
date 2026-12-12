// Opens the tracker page (bk_tracker.html, installed next to the mod in the mods folder) in the
// browser once connected, with the connection in its query so the page connects to the same slot.
#include "apcommon.h"
#include "recomputils.h"
#include "recompconfig.h"

RECOMP_IMPORT(".", void rando_open_local_page(const char* file, const char* query));

#define TRACKER_FILE "bk_tracker.html"

static char url[768];
static u32 url_len;

static void put_char(char c) {
    if (url_len + 1 < sizeof(url)) {
        url[url_len++] = c;
    }
}

static void put_text(const char* text) {
    while (*text) {
        put_char(*text++);
    }
}

// Percent-encodes everything but letters, digits and -._~
static void put_encoded(const char* text) {
    static const char hex[] = "0123456789ABCDEF";
    while (*text) {
        unsigned char c = (unsigned char)*text++;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '.' || c == '_' || c == '~') {
            put_char((char)c);
        } else {
            put_char('%');
            put_char(hex[c >> 4]);
            put_char(hex[c & 0xF]);
        }
    }
}

// Mod setting "open_tracker_on_connect": 0 On, 1 Off.
void rando_tracker_on_connected(const char* server, const char* slot, const char* password) {
    if (recomp_get_config_u32("open_tracker_on_connect") != 0) {
        return;
    }
    url_len = 0;
    put_text("server=");
    put_encoded(server);
    put_text("&slot=");
    put_encoded(slot);
    if (password != NULL && password[0] != '\0') {
        put_text("&password=");
        put_encoded(password);
    }
    url[url_len] = '\0';
    rando_open_local_page(TRACKER_FILE, url);
}
