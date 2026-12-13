/* P4-Net 2i2 firmware entry point. */
#include "nvs_flash.h"
#include "esp_log.h"
#include "board_pins.h"
#include "eth_init.h"
#include "codecs.h"
#include "audio_io.h"
#include "pipeline.h"
#include "net_audio.h"
#include "control.h"
#include "profile.h"
#include "debug_udp.h"

/* 1 = phase-1 bring-up: stream raw TDM slots 0-3 to tools/udp_capture.py instead of running the DSP. */
#define APP_DEBUG_CAPTURE 0

static const char *TAG = "main";

#if APP_DEBUG_CAPTURE
static void debug_cb(const int32_t *rx, int32_t *tx, void *u) { (void)tx; (void)u; debug_udp_push(rx); }
#endif

void app_main(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) { nvs_flash_erase(); nvs_flash_init(); }
    ESP_LOGI(TAG, "P4-Net 2i2, build %s %s", __DATE__, __TIME__);
    eth_init(5000);
    codecs_init();            /* register setup pending T02/T07 */
#if APP_DEBUG_CAPTURE
    debug_udp_start(NET_PC_IP, NET_DEBUG_PORT, 0x0F);
    audio_io_start(debug_cb, NULL);
#else
    if (pipeline_init() != 0) ESP_LOGE(TAG, "pipeline init failed (out of internal RAM?)");
    net_audio_start(NET_AUDIO_PORT);
    control_start();
    audio_io_start(pipeline_block, NULL);
    profile_start(10);
#endif
}
