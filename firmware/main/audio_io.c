#include "audio_io.h"
#include "board_pins.h"
#include "driver/i2s_tdm.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>
#include <stdatomic.h>

static const char *TAG = "audio_io";
static i2s_chan_handle_t s_tx, s_rx;
static audio_block_cb s_cb;
static void *s_user;
static _Atomic uint32_t s_blocks, s_overruns, s_underruns;

static IRAM_ATTR bool on_rx_ovf(i2s_chan_handle_t h, i2s_event_data_t *e, void *u) { s_overruns++; return false; }
static IRAM_ATTR bool on_tx_ovf(i2s_chan_handle_t h, i2s_event_data_t *e, void *u) { s_underruns++; return false; }

static void audio_task(void *arg)
{
    static int32_t rx[AUDIO_BLOCK * AUDIO_RX_SLOTS], tx[AUDIO_BLOCK * AUDIO_TX_SLOTS];
    memset(tx, 0, sizeof tx);
    for (;;) {
        size_t got = 0;
        /* blocks until one full DMA block (32 frames) has arrived */
        if (i2s_channel_read(s_rx, rx, sizeof rx, &got, portMAX_DELAY) != ESP_OK || got != sizeof rx) continue;
        s_cb(rx, tx, s_user);
        size_t put = 0;
        i2s_channel_write(s_tx, tx, sizeof tx, &put, portMAX_DELAY);
        s_blocks++;
    }
}

esp_err_t audio_io_start(audio_block_cb cb, void *user)
{
    s_cb = cb; s_user = user;
    i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_SLAVE);
    cc.dma_desc_num = 3;            /* 3 x 0.67 ms: enough slack, little latency */
    cc.dma_frame_num = AUDIO_BLOCK;
    cc.auto_clear = true;           /* TX plays zeros if the callback is late */
    ESP_ERROR_CHECK(i2s_new_channel(&cc, &s_tx, &s_rx));   /* full duplex: shared BCLK/FSYNC */

    i2s_tdm_slot_mask_t mask = I2S_TDM_SLOT0 | I2S_TDM_SLOT1 | I2S_TDM_SLOT2 | I2S_TDM_SLOT3 |
                               I2S_TDM_SLOT4 | I2S_TDM_SLOT5 | I2S_TDM_SLOT6 | I2S_TDM_SLOT7;
    /* PCM short-frame TDM: 1-BCLK FSYNC pulse, data 1 BCLK after it.
     * The ADC6140/PCM5122 must be set to the same format (TX_OFFSET) by codecs.c. */
    i2s_tdm_config_t tc = {
        .clk_cfg = I2S_TDM_CLK_DEFAULT_CONFIG(AUDIO_FS),
        .slot_cfg = I2S_TDM_PCM_SHORT_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO, mask),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,     /* MCLK comes from the 24.576 MHz XO straight to the codecs */
            .bclk = PIN_I2S_BCLK, .ws = PIN_I2S_FSYNC,
            .dout = PIN_I2S_DOUT, .din = PIN_I2S_DIN,
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_tdm_mode(s_tx, &tc));
    ESP_ERROR_CHECK(i2s_channel_init_tdm_mode(s_rx, &tc));

    i2s_event_callbacks_t rcb = { .on_recv_q_ovf = on_rx_ovf };
    i2s_event_callbacks_t tcb = { .on_send_q_ovf = on_tx_ovf };
    i2s_channel_register_event_callback(s_rx, &rcb, NULL);
    i2s_channel_register_event_callback(s_tx, &tcb, NULL);

    ESP_ERROR_CHECK(i2s_channel_enable(s_tx));
    ESP_ERROR_CHECK(i2s_channel_enable(s_rx));
    BaseType_t ok = xTaskCreatePinnedToCore(audio_task, "audio", 6144, NULL, configMAX_PRIORITIES - 1, NULL, 1);
    ESP_LOGI(TAG, "TDM target 8 slots x 32 bit @ %d Hz, block %d", AUDIO_FS, AUDIO_BLOCK);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

void audio_io_get_stats(uint32_t *blocks, uint32_t *overruns, uint32_t *underruns)
{
    if (blocks) *blocks = s_blocks;
    if (overruns) *overruns = s_overruns;
    if (underruns) *underruns = s_underruns;
}
