#include "net_audio.h"
#include "pipeline.h"
#include "board_pins.h"
#include "p4n.h"
#include "lwip/sockets.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "net_audio";
static net_audio_stats_t s_st;
static int s_sock = -1;
static struct sockaddr_in s_pc;

static void net_task(void *arg)
{
    uint8_t txb[P4N_HDR_BYTES + PL_FRAMES * PL_CAP_CH * 3];
    uint8_t rxb[600];
    int32_t play[PL_FRAMES * 2];
    pl_cap_block_t blk;
    for (;;) {
        /* wake per audio block (or every 2 ms to service the receive side) */
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2));
        while (pipeline_cap_pop(&blk)) {
            p4n_hdr_t h = { P4N_MAGIC, P4N_VERSION, PL_CAP_CH, blk.seq, blk.sample_index };
            int n = p4n_pack(txb, sizeof txb, &h, blk.s, PL_FRAMES);
            if (sendto(s_sock, txb, n, 0, (struct sockaddr *)&s_pc, sizeof s_pc) == n) s_st.tx_pkts++;
            else s_st.tx_err++;
        }
        for (;;) {
            struct sockaddr_in from; socklen_t fl = sizeof from;
            int n = recvfrom(s_sock, rxb, sizeof rxb, MSG_DONTWAIT, (struct sockaddr *)&from, &fl);
            if (n <= 0) break;
            p4n_hdr_t h;
            if (p4n_unpack(rxb, (size_t)n, &h, play, PL_FRAMES) == PL_FRAMES && h.nch == 2) {
                jitbuf_put(&g_pl.play, h.seq, play);
                s_st.rx_pkts++;
                s_pc = from;              /* follow the PC's actual address/port */
            } else {
                s_st.rx_bad++;
            }
        }
    }
}

esp_err_t net_audio_start(uint16_t port)
{
    s_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s_sock < 0) return ESP_FAIL;
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(port), .sin_addr.s_addr = htonl(INADDR_ANY) };
    if (bind(s_sock, (struct sockaddr *)&a, sizeof a) != 0) return ESP_FAIL;
    s_pc = (struct sockaddr_in){ .sin_family = AF_INET, .sin_port = htons(port) };
    inet_pton(AF_INET, NET_PC_IP, &s_pc.sin_addr);
    TaskHandle_t t = NULL;
    if (xTaskCreatePinnedToCore(net_task, "net_audio", 4096, NULL, configMAX_PRIORITIES - 2, &t, 0) != pdPASS) return ESP_ERR_NO_MEM;
    g_pl.net_task = t;
    ESP_LOGI(TAG, "P4N on udp/%u, sending to %s until the PC answers", port, NET_PC_IP);
    return ESP_OK;
}

void net_audio_get_stats(net_audio_stats_t *s) { *s = s_st; }
