#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// Single, uncompressed IN question. Return our address for A and no data for AAAA.
// Do not forward requests, cache answers, or reflect additional records.
static inline size_t dns_reply(uint8_t *q, size_t n, size_t capacity) {
    static const uint8_t answer[] = {
        0xc0,12, 0,1, 0,1, 0,0,0,0, 0,4, 192,168,4,1
    };
    if (n < 17 || n > capacity || (q[2] & 0xf8) || q[4] || q[5] != 1) return 0;
    size_t i = 12;
    while (i < n && q[i]) {
        if (q[i] > 63) return 0;
        i += (size_t)q[i] + 1;
    }
    if (i > 266 || i+5 > n || q[i+1] || q[i+3] || q[i+4] != 1) return 0;
    bool ipv4 = q[i+2] == 1;
    if (!ipv4 && q[i+2] != 28) return 0;
    i += 5;
    if (ipv4 && capacity-i < sizeof(answer)) return 0;
    q[2] = 0x84 | (q[2] & 1);
    q[3] = 0;
    memset(q+6, 0, 6);
    if (!ipv4) return i;
    q[7] = 1;
    memcpy(q+i, answer, sizeof(answer));
    return i + sizeof(answer);
}
