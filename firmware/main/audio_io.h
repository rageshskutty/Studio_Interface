/* TDM RX + TX on one I2S port in target (slave) mode: BCLK/FSYNC come from ADC6140 #1.
 * One callback per 32-frame block, from a task pinned to core 1. */
#ifndef AUDIO_IO_H
#define AUDIO_IO_H
#include <stdint.h>
#include "esp_err.h"

#define AUDIO_FS        48000
#define AUDIO_BLOCK     32
#define AUDIO_RX_SLOTS  8
#define AUDIO_TX_SLOTS  8   /* same frame as RX; the DAC reads slots 0-1 */

/* rx: AUDIO_BLOCK * AUDIO_RX_SLOTS interleaved, 32-bit left-justified samples.
 * tx: AUDIO_BLOCK * AUDIO_TX_SLOTS interleaved, filled by the callback. */
typedef void (*audio_block_cb)(const int32_t *rx, int32_t *tx, void *user);

esp_err_t audio_io_start(audio_block_cb cb, void *user);
void      audio_io_get_stats(uint32_t *blocks, uint32_t *overruns, uint32_t *underruns);
#endif
