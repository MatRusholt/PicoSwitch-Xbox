#pragma once
#include "players.h"
#include <string.h>

enum Route { INVALID, PAGE, STATUS, SAVE, OPEN_PAIR, END_PAIR, PORTAL };

// Browser origin checks are not authorization. Only physical input commits changes.
static inline bool stage_route(Players *p, enum Route r, uint8_t labels, uint8_t zone) {
    switch (r) {
    case SAVE: return request_change(p, OPTIONS, labels, zone);
    case OPEN_PAIR: return request_change(p, START_PAIR, 0, 0);
    case END_PAIR: return request_change(p, STOP_PAIR, 0, 0);
    default: return false;
    }
}
static inline enum Route route(char *request, uint8_t *labels, uint8_t *zone) {
    char *end = strstr(request, "\r\n\r\n");
    if (!end) return INVALID;
    end[2] = 0;
    // HTTP field names are case insensitive. Leave paths and values intact.
    char *line = strstr(request, "\r\n") + 2;
    while (line < end) {
        char *next = strstr(line, "\r\n");
        if (!next) return INVALID;
        for (char *p = line; p < next && *p != ':'; p++)
            if (*p >= 'A' && *p <= 'Z') *p += 'a' - 'A';
        line = next + 2;
    }
    if (!strstr(request, "\r\nhost: 192.168.4.1\r\n")) {
        // HTTP connectivity checks may trigger the phone's network sign-in sheet.
        if (!strncmp(request, "GET /", 5) && strncmp(request, "GET /status ", 12)
            && strstr(request, "\r\nhost: ")) return PORTAL;
        return INVALID;
    }
    if (!strncmp(request, "GET / HTTP/1.1\r\n", 16)) return PAGE;
    if (!strncmp(request, "GET /status HTTP/1.1\r\n", 22)) return STATUS;
    if (!strstr(request, "\r\norigin: http://192.168.4.1\r\n") ||
        !strstr(request, "\r\nx-pico: 1\r\n")) return INVALID;
    char *space = strstr(request, " HTTP/1.1\r\n");
    if (!space) return INVALID;
    *space = 0;
    if (!strcmp(request, "POST /pair")) return OPEN_PAIR;
    if (!strcmp(request, "POST /close")) return END_PAIR;
    if (strncmp(request, "POST /save/", 11)) return INVALID;
    char *p = request + 11;
    if ((*p != '0' && *p != '1') || p[1] != '/') return INVALID;
    *labels = *p - '0';
    p += 2;
    if (!*p || strlen(p) > 2) return INVALID;
    *zone = 0;
    for (; *p; p++) {
        if (*p < '0' || *p > '9') return INVALID;
        *zone = *zone * 10 + *p - '0';
    }
    return *zone <= MAX_ZONE ? SAVE : INVALID;
}
