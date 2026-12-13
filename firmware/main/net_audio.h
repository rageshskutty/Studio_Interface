#ifndef NET_AUDIO_H
#define NET_AUDIO_H
#include <stdint.h>
#include "esp_err.h"
typedef struct { uint32_t tx_pkts, rx_pkts, rx_bad, tx_err; } net_audio_stats_t;
/* Starts the P4N UDP task on core 0. Sends to NET_PC_IP until a playback packet
 * arrives, then to whatever address the PC sends from. */
esp_err_t net_audio_start(uint16_t port);
void net_audio_get_stats(net_audio_stats_t *s);
#endif
