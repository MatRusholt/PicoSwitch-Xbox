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
#include <string.h>
static char setup_key[17];
static bool setup_labels;

void publish_setup(const char *key, bool labels) {
    critical_section_enter_blocking(&lock);
    if (key) memcpy(setup_key, key, sizeof(setup_key));
    else memset(setup_key, 0, sizeof(setup_key));
    setup_labels = labels;
    critical_section_exit(&lock);
}

void read_setup(char key[17], bool *labels) {
    critical_section_enter_blocking(&lock);
    memcpy(key, setup_key, sizeof(setup_key));
    *labels = setup_labels;
    critical_section_exit(&lock);
}
