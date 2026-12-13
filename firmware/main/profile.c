#include "profile.h"
#include "pipeline.h"
#include "audio_io.h"
#include "net_audio.h"
#include "esp_cpu.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "profile";
static const char *NAMES[PL_M_COUNT] = { "hpf", "dyneq", "comp", "sat", "eq", "deess" };
static uint32_t cycles(void) { return (uint32_t)esp_cpu_get_cycle_count(); }

static void profile_task(void *arg)
{
    int period = (int)(intptr_t)arg;
    uint32_t b0 = 0;
    const uint32_t budget = (uint32_t)((uint64_t)CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ * 1000000ull * AUDIO_BLOCK / AUDIO_FS);
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(period * 1000));
        uint32_t blocks, ovr, und; audio_io_get_stats(&blocks, &ovr, &und);
        uint32_t nb = blocks - b0; b0 = blocks;
        if (!nb) { ESP_LOGW(TAG, "no audio blocks (no BCLK?)"); continue; }
        uint32_t tot = 0, tot_max = 0;
        for (int c = 0; c < 2; c++) {
            uint32_t sum[DSP_CHAIN_MAX_MODS], mx[DSP_CHAIN_MAX_MODS];
            dsp_chain_take_cycles(&g_pl.chain[c], sum, mx);
            for (int m = 0; m < PL_M_COUNT; m++) {
                if (c == 0) ESP_LOGI(TAG, "  %-6s avg %6lu  max %6lu cycles/block", NAMES[m], (unsigned long)(sum[m] / nb), (unsigned long)mx[m]);
                tot += sum[m] / nb; tot_max += mx[m];
            }
        }
        net_audio_stats_t ns; net_audio_get_stats(&ns);
        ESP_LOGI(TAG, "2 chains: avg %lu, sum-of-max %lu of %lu cycles/block (%.0f %% / %.0f %%); blocks %lu, overruns %lu, underruns %lu",
                 (unsigned long)tot, (unsigned long)tot_max, (unsigned long)budget, 100.0 * tot / budget, 100.0 * tot_max / budget,
                 (unsigned long)blocks, (unsigned long)ovr, (unsigned long)und);
        ESP_LOGI(TAG, "net: tx %lu rx %lu bad %lu; playback played %lu underruns %lu late %lu; capture dropped %lu",
                 (unsigned long)ns.tx_pkts, (unsigned long)ns.rx_pkts, (unsigned long)ns.rx_bad,
                 (unsigned long)g_pl.play.played, (unsigned long)g_pl.play.underruns, (unsigned long)g_pl.play.rx_late,
                 (unsigned long)g_pl.cap_dropped);
    }
}

void profile_start(int period_s)
{
    for (int c = 0; c < 2; c++) g_pl.chain[c].cycle_fn = cycles;
    xTaskCreatePinnedToCore(profile_task, "profile", 4096, (void *)(intptr_t)period_s, 2, NULL, 0);
}
