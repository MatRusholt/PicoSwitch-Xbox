#pragma once
#include "players.h"
void service_controls(void);
bool web_start(Players *players);
void web_stop(void);
void publish_setup(bool wifi, bool labels);
bool read_setup(bool *labels);
// Read-only status strings for hardware checks. Never include radio addresses or keys.
void radio_stage(const char *text);
void radio_counters(uint32_t tick, uint32_t held, uint32_t previous, uint32_t seconds);
void read_radio(uint8_t index, char text[32]);
