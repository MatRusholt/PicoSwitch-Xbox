#include "report.h"
#include "sdkconfig.h"
#include "pico/critical_section.h"

// Core 1 publishes one snapshot per player. USB can poll each independently.
static critical_section_t lock;
static SwitchOutReport slots[CONFIG_BLUEPAD32_MAX_DEVICES];
_Static_assert(sizeof(SwitchOutReport) == 8, "Unexpected USB report size");

void init_gamepad_reports(void) {
    critical_section_init(&lock);
    for (unsigned i = 0; i < CONFIG_BLUEPAD32_MAX_DEVICES; i++) {
        slots[i] = (SwitchOutReport){.hat = SWITCH_HAT_NOTHING,
            .lx = SWITCH_JOYSTICK_MID, .ly = SWITCH_JOYSTICK_MID,
            .rx = SWITCH_JOYSTICK_MID, .ry = SWITCH_JOYSTICK_MID};
    }
}

void set_global_gamepad_report(SwitchIdxOutReport *src) {
    if (!src || src->idx >= CONFIG_BLUEPAD32_MAX_DEVICES) return;
    critical_section_enter_blocking(&lock);
    slots[src->idx] = src->report;
    critical_section_exit(&lock);
}

void get_global_gamepad_report(SwitchIdxOutReport *dest) {
    if (!dest || dest->idx >= CONFIG_BLUEPAD32_MAX_DEVICES) return;
    critical_section_enter_blocking(&lock);
    dest->report = slots[dest->idx];
    critical_section_exit(&lock);
}

#include "setup.h"
static bool setup_wifi, setup_labels;

void publish_setup(bool wifi, bool labels) {
    critical_section_enter_blocking(&lock);
    setup_wifi = wifi;
    setup_labels = labels;
    critical_section_exit(&lock);
}

bool read_setup(bool *labels) {
    critical_section_enter_blocking(&lock);
    bool wifi = setup_wifi;
    *labels = setup_labels;
    critical_section_exit(&lock);
    return wifi;
}

#include <stdio.h>
#include <string.h>
static char radio_text[2][32] = {"boot","waiting"};

void radio_stage(const char *text) {
    critical_section_enter_blocking(&lock);
    strncpy(radio_text[0], text, sizeof(radio_text[0])-1);
    critical_section_exit(&lock);
}

void radio_counters(uint32_t tick, uint32_t held, uint32_t previous, uint32_t seconds) {
    char text[32] = {0};
    snprintf(text, sizeof(text), "%u %u %u %u", (unsigned)tick, (unsigned)held,
             (unsigned)previous, (unsigned)seconds);
    critical_section_enter_blocking(&lock);
    memcpy(radio_text[1], text, sizeof(text));
    critical_section_exit(&lock);
}

void read_radio(uint8_t index, char text[32]) {
    critical_section_enter_blocking(&lock);
    memcpy(text, radio_text[index == 7], 32);
    critical_section_exit(&lock);
}
