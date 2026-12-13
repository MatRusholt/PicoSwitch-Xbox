// PicoSwitch Xbox, adapted from PicoSwitch WGA (Apache-2.0).
#include <pico/cyw43_arch.h>
#include <pico/stdlib.h>
#include <pico/multicore.h>
#include <pico/flash.h>
#include <uni.h>
#include "usb.h"
#include "report.h"
#include "setup.h"

struct uni_platform *get_my_platform(void);
static uint32_t radio_stack[3072] __attribute__((aligned(8)));

static void radio_task(void) {
    radio_stage("init");
    if (cyw43_arch_init()) { radio_stage("init error"); return; }
    radio_stage("bluetooth");
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    uni_platform_set_custom(get_my_platform());
    uni_init(0, NULL);
    // BTstack and lwIP share this polling context. Never start the AP inside a callback.
    for (;;) {
        cyw43_arch_poll();
        service_controls();
        cyw43_arch_wait_for_work_until(make_timeout_time_ms(2));
    }
}

int main(void) {
    stdio_init_all();
    init_gamepad_reports();
    if (!flash_safe_execute_core_init()) return 1;
    multicore_launch_core1_with_stack(radio_task, radio_stack, sizeof(radio_stack));
    usb_core_task();
    return 0;
}
