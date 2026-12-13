#pragma once
#include "players.h"
void service_controls(void);
bool web_start(Players *players);
void web_stop(void);
void publish_setup(bool wifi, bool labels);
bool read_setup(bool *labels);
