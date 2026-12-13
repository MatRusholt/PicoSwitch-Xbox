#pragma once
#include <stdbool.h>
#include "SwitchDescriptors.h"

enum { PLAYERS = 4, PAIR_MS = 90000, WIFI_MS = 180000, CONFIRM_MS = 20000, MAX_ZONE = 32 };
typedef struct {
    uint8_t version, labels, zone;
    uint8_t addr[PLAYERS][6];
    char key[17]; // Keep the 2.0 flash record compatible for rollback only.
} Settings;

typedef struct {
    uint16_t buttons; // Nintendo USB masks, matched by letter
    uint8_t hat, battery;
    int32_t axes[4];
} Pad;

enum Change { NO_CHANGE, OPTIONS, START_PAIR, STOP_PAIR };
enum Outcome { IDLE, WAITING, ACCEPTED, EXPIRED, FAILED };
typedef struct {
    enum Change change;
    uint8_t labels, zone;
    uint32_t left;
    bool armed;
} Pending;

typedef struct {
    Settings cfg;
    Pending pending;
    enum Outcome outcome;
    bool began_in_wifi;
    void *owner[PLAYERS];
    Pad pad[PLAYERS];
    uint32_t pair_left, wifi_left, held;
} Players;

enum Action { NONE, PAIR, WIFI, RESET, CONFIRM };
bool request_change(Players *p, enum Change change, uint8_t labels, uint8_t zone);
void end_setup(Players *p);
void confirm_change(Players *p, bool (*apply)(uint8_t, uint8_t));
bool valid_settings(const Settings *s);
bool known(const Settings *s, int slot);
int choose_slot(const Players *p, const uint8_t addr[6]);
int find_pad(const Players *p, const void *device);
void release_pad(Players *p, int slot);
SwitchOutReport output(const Players *p, int slot);
enum Action advance(Players *p, uint32_t elapsed, bool pressed);
bool led_on(const Players *p, uint32_t now);
