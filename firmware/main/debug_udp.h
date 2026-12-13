#ifndef DEBUG_UDP_H
#define DEBUG_UDP_H
#include <stdint.h>
#include "esp_err.h"
/* T04 phase-1 debug path: raw TDM slots to tools/udp_capture.py.
 * Packet: u32 seq + 32 frames x popcount(slot_mask) x int32 (LE). */
esp_err_t debug_udp_start(const char *dest_ip, uint16_t port, uint8_t slot_mask);
/* Called from the audio callback; copies the block into a ring, never blocks. */
void debug_udp_push(const int32_t *rx);
#endif
