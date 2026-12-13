#pragma once
#include <stdbool.h>
#include "SwitchDescriptors.h"

enum { PLAYERS = 4, PAIR_MS = 90000, WIFI_MS = 300000, MAX_ZONE = 32 };
typedef struct {
    uint8_t version, labels, zone;
    uint8_t addr[PLAYERS][6];
    char key[17];
} Settings;

typedef struct {
    uint16_t buttons; // Nintendo USB masks, matched by letter
    uint8_t hat, battery;
    int32_t axes[4];
} Pad;

typedef struct {
    Settings cfg;
    void *owner[PLAYERS];
    Pad pad[PLAYERS];
    uint32_t pair_left, wifi_left, held;
} Players;

enum Action { NONE, PAIR, WIFI, RESET };
bool valid_settings(const Settings *s);
bool known(const Settings *s, int slot);
int choose_slot(const Players *p, const uint8_t addr[6]);
int find_pad(const Players *p, const void *device);
void release_pad(Players *p, int slot);
SwitchOutReport output(const Players *p, int slot);
enum Action advance(Players *p, uint32_t elapsed, bool pressed);
bool led_on(const Players *p, uint32_t now);
