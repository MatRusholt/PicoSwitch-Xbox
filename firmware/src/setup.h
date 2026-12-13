#pragma once
#include "players.h"
void service_controls(void);
bool web_start(Players *players);
void web_stop(void);
bool apply_options(uint8_t labels, uint8_t zone);
void publish_setup(const char *key, bool labels);
void read_setup(char key[17], bool *labels);
