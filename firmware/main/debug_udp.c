#include "debug_udp.h"
#include "audio_io.h"
#include "lwip/sockets.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdatomic.h>

#define DBG_SLOTS 16
static int32_t s_ring[DBG_SLOTS][AUDIO_BLOCK * AUDIO_RX_SLOTS];
static _Atomic uint32_t s_head, s_tail;
static uint8_t s_mask, s_n;
static int s_sock = -1;
static struct sockaddr_in s_dst;
static TaskHandle_t s_task;

void debug_udp_push(const int32_t *rx)
{
    uint32_t h = atomic_load(&s_head), t = atomic_load(&s_tail);
    if (h - t >= DBG_SLOTS) return;
    memcpy(s_ring[h % DBG_SLOTS], rx, sizeof s_ring[0]);
    atomic_store(&s_head, h + 1);
    if (s_task) xTaskNotifyGive(s_task);
}

static void dbg_task(void *arg)
{
    static uint8_t pkt[4 + AUDIO_BLOCK * AUDIO_RX_SLOTS * 4];
    uint32_t seq = 0;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10));
        while (atomic_load(&s_tail) != atomic_load(&s_head)) {
            const int32_t *b = s_ring[atomic_load(&s_tail) % DBG_SLOTS];
            memcpy(pkt, &seq, 4);
            int32_t *o = (int32_t *)(pkt + 4);
            for (int f = 0; f < AUDIO_BLOCK; f++)
                for (int sl = 0; sl < AUDIO_RX_SLOTS; sl++)
                    if (s_mask & (1u << sl)) *o++ = b[f * AUDIO_RX_SLOTS + sl];
            sendto(s_sock, pkt, 4 + AUDIO_BLOCK * s_n * 4, 0, (struct sockaddr *)&s_dst, sizeof s_dst);
            seq++;
            atomic_fetch_add(&s_tail, 1);
        }
    }
}

esp_err_t debug_udp_start(const char *dest_ip, uint16_t port, uint8_t slot_mask)
{
    s_mask = slot_mask; s_n = (uint8_t)__builtin_popcount(slot_mask);
    s_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s_sock < 0 || !s_n) return ESP_FAIL;
    s_dst = (struct sockaddr_in){ .sin_family = AF_INET, .sin_port = htons(port) };
    inet_pton(AF_INET, dest_ip, &s_dst.sin_addr);
    return xTaskCreatePinnedToCore(dbg_task, "dbg_udp", 4096, NULL, 5, &s_task, 0) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
