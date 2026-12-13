// PicoSwitch Xbox, adapted from PicoSwitch WGA (Apache-2.0).
#include <string.h>
#include <stdio.h>
#include <pico/cyw43_arch.h>
#include <pico/rand.h>
#include <pico/flash.h>
#include <hardware/watchdog.h>
#include <hardware/structs/ioqspi.h>
#include <hardware/structs/sio.h>
#include <uni.h>
#include <btstack_tlv.h>
#include "report.h"
#include "setup.h"

_Static_assert(PLAYERS == CONFIG_BLUEPAD32_MAX_DEVICES, "slot count mismatch");
static Players players;
static const btstack_tlv_t *store;
static void *context;
static const uint32_t tag = 0x50535832; // PSX2
static bool started, ap;
static uint32_t last;

static bool persist(const Settings *next) {
    if (!store || !valid_settings(next)) return false;
    if (store->store_tag(context, tag, (const uint8_t *)next, sizeof(*next))) return false;
    players.cfg = *next;
    return true;
}

static void send_slot(int slot) {
    SwitchIdxOutReport r = {.idx = slot, .report = output(&players, slot)};
    set_global_gamepad_report(&r);
}

static bool apply_options(uint8_t labels, uint8_t zone) {
    Settings next = players.cfg;
    if (labels == next.labels && zone == next.zone) return true;
    next.labels = labels;
    next.zone = zone;
    if (!persist(&next)) return false;
    publish_setup(ap, labels);
    for (int i = 0; i < PLAYERS; i++) send_slot(i);
    return true;
}

static void init(int argc, const char **argv) {
    (void)argc;
    (void)argv;
}

static void ready(void) {
    btstack_tlv_get_instance(&store, &context);
    Settings s = {0};
    if (!store) { radio_stage("storage unavailable"); return; }
    if (store->get_tag(context, tag, (uint8_t *)&s, sizeof(s)) != sizeof(s) || !valid_settings(&s)) {
        s = (Settings){.version=2, .zone=10};
        snprintf(s.key, sizeof(s.key), "%08lx%08lx", (unsigned long)get_rand_32(), (unsigned long)get_rand_32());
        if (!persist(&s)) { radio_stage("storage failed"); return; }
    }
    players.cfg = s;
    publish_setup(false, s.labels);
    for (int i = 0; i < PLAYERS; i++) release_pad(&players, i);
    if (!known(&s, 0)) players.pair_left = PAIR_MS;
    last = to_ms_since_boot(get_absolute_time());
    started = true;
    radio_stage("ready");
    uni_bt_enable_new_connections_unsafe(true);
}

// Bluepad32 calls this for BLE discovery and BR/EDR inquiry/incoming HID.
bool picoswitch_accept(const uint8_t *addr) {
    return started && choose_slot(&players, addr) >= 0;
}

static void connected(uni_hid_device_t *d) { (void)d; }

static uni_error_t register_pad(uni_hid_device_t *d) {
    if (uni_hid_device_is_virtual_device(d) || !uni_hid_device_is_gamepad(d)) return UNI_ERROR_INVALID_DEVICE;
    int slot = choose_slot(&players, d->conn.btaddr);
    if (slot < 0 || (players.owner[slot] && players.owner[slot] != d)) return UNI_ERROR_INVALID_DEVICE;
    if (!known(&players.cfg, slot)) {
        Settings next = players.cfg;
        memcpy(next.addr[slot], d->conn.btaddr, 6);
        if (!persist(&next)) return UNI_ERROR_INVALID_DEVICE;
    }
    players.owner[slot] = d;
    return UNI_ERROR_SUCCESS;
}

static void disconnected(uni_hid_device_t *d) {
    int slot = find_pad(&players, d);
    if (slot < 0) return;
    release_pad(&players, slot);
    send_slot(slot);
}

static uint8_t hat(uint8_t dpad) {
    switch (dpad) {
    case DPAD_UP: return SWITCH_HAT_UP;
    case DPAD_UP | DPAD_RIGHT: return SWITCH_HAT_UPRIGHT;
    case DPAD_RIGHT: return SWITCH_HAT_RIGHT;
    case DPAD_DOWN | DPAD_RIGHT: return SWITCH_HAT_DOWNRIGHT;
    case DPAD_DOWN: return SWITCH_HAT_DOWN;
    case DPAD_DOWN | DPAD_LEFT: return SWITCH_HAT_DOWNLEFT;
    case DPAD_LEFT: return SWITCH_HAT_LEFT;
    case DPAD_UP | DPAD_LEFT: return SWITCH_HAT_UPLEFT;
    default: return SWITCH_HAT_NOTHING;
    }
}

static void data(uni_hid_device_t *d, uni_controller_t *ctl) {
    int slot = find_pad(&players, d);
    if (slot < 0 || ctl->klass != UNI_CONTROLLER_CLASS_GAMEPAD) return;
    uni_gamepad_t *g = &ctl->gamepad;
    uint16_t b = 0;
    if (g->buttons & BUTTON_A) b |= SWITCH_MASK_A;
    if (g->buttons & BUTTON_B) b |= SWITCH_MASK_B;
    if (g->buttons & BUTTON_X) b |= SWITCH_MASK_X;
    if (g->buttons & BUTTON_Y) b |= SWITCH_MASK_Y;
    if (g->buttons & BUTTON_SHOULDER_L) b |= SWITCH_MASK_L;
    if (g->buttons & BUTTON_SHOULDER_R) b |= SWITCH_MASK_R;
    if (g->buttons & BUTTON_THUMB_L) b |= SWITCH_MASK_L3;
    if (g->buttons & BUTTON_THUMB_R) b |= SWITCH_MASK_R3;
    if (g->brake) b |= SWITCH_MASK_ZL;
    if (g->throttle) b |= SWITCH_MASK_ZR;
    if (g->misc_buttons & MISC_BUTTON_SYSTEM) b |= SWITCH_MASK_HOME;
    if (g->misc_buttons & MISC_BUTTON_CAPTURE) b |= SWITCH_MASK_CAPTURE;
    if (g->misc_buttons & MISC_BUTTON_BACK) b |= SWITCH_MASK_MINUS;
    if (g->misc_buttons & MISC_BUTTON_HOME) b |= SWITCH_MASK_PLUS;
    players.pad[slot] = (Pad){.buttons=b, .hat=hat(g->dpad),
        .battery=ctl->battery ? ctl->battery : players.pad[slot].battery,
        .axes={g->axis_x, g->axis_y, g->axis_rx, g->axis_ry}};
    send_slot(slot);
}

// Based on picoboard/button, Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
// BSD-3-Clause. flash_safe_execute parks USB core and masks local interrupts.
static void __no_inline_not_in_flash_func(sample_button)(void *result) {
    hw_write_masked(&ioqspi_hw->io[1].ctrl, GPIO_OVERRIDE_LOW << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
                    IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
    for (volatile int i = 0; i < 1000; i++) {}
    *(bool *)result = !(sio_hw->gpio_hi_in & 2u);
    hw_write_masked(&ioqspi_hw->io[1].ctrl, GPIO_OVERRIDE_NORMAL << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
                    IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
}

void service_controls(void) {
    uint32_t now = to_ms_since_boot(get_absolute_time());
    if (!started || now - last < 40) return;
    bool down = false;
    static uint32_t previous, updated;
    if (flash_safe_execute(sample_button, &down, 20) != PICO_OK) {
        radio_stage("button read error");
        return;
    }
    if (!down && players.held) previous = players.held;
    enum Action action = advance(&players, now - last, down);
    if (now - updated >= 200 || action != NONE) {
        updated = now;
        radio_counters(now, players.held, previous, players.wifi_left/1000);
    }
    last = now;
    if (action == RESET) {
        uni_bt_del_keys_unsafe();
        store->delete_tag(context, tag);
        watchdog_reboot(0, 0, 50);
        while (true) tight_loop_contents();
    }
    if (action == CONFIRM) confirm_change(&players, apply_options);
    if (action == PAIR) players.pair_left = PAIR_MS;
    if (action == WIFI) players.wifi_left = ap ? 0 : WIFI_MS;
    if (ap && !players.wifi_left) {
        end_setup(&players);
        web_stop();
        radio_stage("stopped");
        ap = false;
        publish_setup(false, players.cfg.labels);
    } else if (!ap && players.wifi_left) {
        ap = web_start(&players);
        if (ap) publish_setup(true, players.cfg.labels);
        else end_setup(&players);
    }
    static bool lit = true;
    bool next = led_on(&players, now);
    if (next != lit) cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, next);
    lit = next;
}

static const uni_property_t *property(uni_property_idx_t idx) { (void)idx; return NULL; }
static void oob(uni_platform_oob_event_t event, void *arg) { (void)event; (void)arg; }

struct uni_platform *get_my_platform(void) {
    static struct uni_platform platform = {
        .name = "PicoSwitch Xbox", .init = init, .on_init_complete = ready,
        .on_device_connected = connected, .on_device_disconnected = disconnected,
        .on_device_ready = register_pad, .on_controller_data = data,
        .get_property = property, .on_oob_event = oob
    };
    return &platform;
}
