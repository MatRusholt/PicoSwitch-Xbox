#include "usb.h"
#include "tusb.h"
#include "sdkconfig.h"
#include "report.h"

_Static_assert(CFG_TUD_HID == CONFIG_BLUEPAD32_MAX_DEVICES, "USB/Bluetooth slot mismatch");

void usb_core_task(void) {
    tusb_init();
    for (;;) {
        tud_task();
        if (!tud_ready()) continue;
        for (uint8_t i = 0; i < CFG_TUD_HID; ++i) {
            if (!tud_hid_n_ready(i)) continue;
            SwitchIdxOutReport r = {.idx = i};
            get_global_gamepad_report(&r);
            tud_hid_n_report(i, 0, &r.report, sizeof(r.report));
        }
    }
}
