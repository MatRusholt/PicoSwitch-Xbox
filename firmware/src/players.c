#include "players.h"
#include <string.h>

static const uint8_t empty[6];

bool known(const Settings *s, int slot) {
    return memcmp(s->addr[slot], empty, 6) != 0;
}

bool valid_settings(const Settings *s) {
    if (s->version != 2 || s->labels > 1 || s->zone > MAX_ZONE || s->key[16]) return false;
    if (strspn(s->key, "0123456789abcdef") != 16) return false;
    for (int i = 1; i < PLAYERS; i++)
        for (int j = 0; j < i; j++)
            if (known(s, i) && !memcmp(s->addr[i], s->addr[j], 6)) return false;
    return true;
}

int choose_slot(const Players *p, const uint8_t addr[6]) {
    if (!memcmp(addr, empty, 6)) return -1;
    int free_slot = -1;
    for (int i = 0; i < PLAYERS; i++) {
        if (!memcmp(p->cfg.addr[i], addr, 6)) return i;
        if (!known(&p->cfg, i) && free_slot < 0) free_slot = i;
    }
    return p->pair_left ? free_slot : -1;
}

int find_pad(const Players *p, const void *device) {
    for (int i = 0; i < PLAYERS; i++)
        if (device && p->owner[i] == device) return i;
    return -1;
}

void release_pad(Players *p, int slot) {
    p->owner[slot] = NULL;
    p->pad[slot] = (Pad){.hat = SWITCH_HAT_NOTHING};
}

static uint8_t axis(int32_t x, int zone) {
    if (x <= -512) return 0;
    if (x >= 511) return 255;
    int v = (x + 513) / 4;
    return v > 128 - zone && v < 128 + zone ? 128 : v;
}

SwitchOutReport output(const Players *p, int slot) {
    const Pad *g = &p->pad[slot];
    uint16_t b = g->buttons;
    if (!p->cfg.labels) {
        b = (b & ~15u) | ((b & SWITCH_MASK_A) >> 1) | ((b & SWITCH_MASK_B) << 1)
            | ((b & SWITCH_MASK_X) >> 3) | ((b & SWITCH_MASK_Y) << 3);
    }
    int z = p->cfg.zone;
    return (SwitchOutReport){.buttons=b, .hat=g->hat,
        .lx=axis(g->axes[0],z), .ly=axis(g->axes[1],z),
        .rx=axis(g->axes[2],z), .ry=axis(g->axes[3],z)};
}

static uint32_t remaining(uint32_t t, uint32_t dt) { return t > dt ? t - dt : 0; }

// Only one immutable request per confirmation. Network handlers never call apply().
bool request_change(Players *p, enum Change change, uint8_t labels, uint8_t zone) {
    if (p->wifi_left < 2000 || p->pending.left || p->held) return false;
    if (change != OPTIONS && change != START_PAIR && change != STOP_PAIR) return false;
    if (change == OPTIONS && (labels > 1 || zone > MAX_ZONE)) return false;
    p->pending = (Pending){change, labels, zone,
        p->wifi_left < CONFIRM_MS ? p->wifi_left : CONFIRM_MS, false};
    p->outcome = WAITING;
    return true;
}

void end_setup(Players *p) {
    p->wifi_left = 0;
    p->pending = (Pending){0};
    p->outcome = IDLE;
}

void confirm_change(Players *p, bool (*apply)(uint8_t, uint8_t)) {
    Pending request = p->pending;
    if (!p->wifi_left || !request.left || !request.armed) return;
    p->pending = (Pending){0};
    p->outcome = ACCEPTED;
    switch (request.change) {
    case START_PAIR: p->pair_left = PAIR_MS; break;
    case STOP_PAIR: p->pair_left = 0; break;
    case OPTIONS:
        if (!apply(request.labels, request.zone)) p->outcome = FAILED;
        break;
    default: p->outcome = FAILED; break;
    }
}

enum Action advance(Players *p, uint32_t elapsed, bool pressed) {
    p->pair_left = remaining(p->pair_left, elapsed);
    if (pressed && !p->held) p->began_in_wifi = p->wifi_left > 0;
    p->wifi_left = remaining(p->wifi_left, elapsed);
    if (p->pending.left) {
        p->pending.left = remaining(p->pending.left, elapsed);
        if (!p->pending.left || !p->wifi_left) {
            p->pending = (Pending){0};
            p->outcome = EXPIRED;
        }
    }
    if (pressed) {
        if (p->held < 11000) p->held += elapsed > 100 ? 100 : elapsed;
        return NONE;
    }
    // Require a sampled release after staging, then a fresh press and release.
    if (!p->held && p->pending.left) p->pending.armed = true;
    uint32_t t = p->held;
    p->held = 0;
    if (t >= 10000) return RESET;
    // A hold crossing the AP timeout must neither reopen Wi-Fi nor start pairing.
    if (p->began_in_wifi && !p->wifi_left) return NONE;
    if (t >= 2500 && t < 7000) return WIFI;
    if (t >= 80 && t < 1500) {
        if (!p->wifi_left) return PAIR;
        return p->pending.armed && p->pending.left ? CONFIRM : NONE;
    }
    return NONE;
}

bool led_on(const Players *p, uint32_t now) {
    if (p->held >= 10000) return (now % 160) < 80;
    if (p->held >= 2500) return true;
    if (p->pending.left) {
        uint32_t ms = now % 1100;
        return ms < 100 || (ms >= 220 && ms < 320);
    }
    if (p->pair_left) return now % 400 < 200;
    if (p->wifi_left) return now % 1500 < 1300;
    int count = 0;
    for (int i = 0; i < PLAYERS; i++) count += p->owner[i] != NULL;
    uint32_t phase = now % 3000;
    return count ? phase < 400 * count && phase % 400 < 200 : phase < 50;
}
