/* box-sim: stands in for the ESP32-P4 on a PC. Sends 4-channel capture packets
 * every 32 frames of a 48 kHz clock, plays received packets through the same
 * jitter buffer the firmware uses, and reports underruns, late and duplicate packets.
 *
 *   box-sim --pc 127.0.0.1 [--port 47000] [--local-port 47002] [--seconds 10]
 */
#include "net.h"
#include "p4n.h"
#include "jitbuf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define FRAMES 32

int main(int argc, char **argv)
{
    const char *pc = "127.0.0.1"; int port = 47000, lport = 47002; double secs = 10;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--pc") && i + 1 < argc) pc = argv[++i];
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--local-port") && i + 1 < argc) lport = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) secs = atof(argv[++i]);
    }
    net_init();
    sock_t s = net_udp_bind((uint16_t)lport);
    if (s == SOCK_BAD) { fprintf(stderr, "bind failed\n"); return 1; }
    net_set_nonblocking(s);
    struct sockaddr_in to; net_addr(&to, pc, (uint16_t)port);
    raise_thread_priority();
    static jitbuf_t jb; jitbuf_init(&jb, 2, FRAMES * 2);
    uint8_t tx[1024], rx[1024];
    int32_t cap[FRAMES * 4], play[FRAMES * 2];
    p4n_hdr_t h = { P4N_MAGIC, P4N_VERSION, 4, 0, 0 }, rh;
    double ph = 0;
    const double period = 1e6 * FRAMES / 48000.0;
    uint64_t t0 = now_us(), blocks = (uint64_t)(secs * 48000 / FRAMES);
    for (uint64_t k = 0; k < blocks; k++) {
        sleep_until_us(t0 + (uint64_t)(k * period));
        /* audio "interrupt": consume one playback block, produce one capture block */
        jitbuf_get(&jb, play);
        for (int i = 0; i < FRAMES; i++) {
            int32_t v = (int32_t)(0.1 * 8388607 * sin(ph)); ph += 2 * 3.14159265358979 * 440 / 48000;
            cap[4 * i] = cap[4 * i + 1] = v; cap[4 * i + 2] = cap[4 * i + 3] = v / 2;
        }
        h.seq = (uint32_t)k; h.sample_index = k * FRAMES;
        int len = p4n_pack(tx, sizeof tx, &h, cap, FRAMES);
        net_sendto(s, tx, (size_t)len, &to);
        /* network "task": drain whatever playback arrived */
        for (;;) {
            struct sockaddr_in from;
            int n = net_recvfrom(s, rx, sizeof rx, &from);
            if (n <= 0) break;
            if (p4n_unpack(rx, (size_t)n, &rh, play, FRAMES) == FRAMES) jitbuf_put(&jb, rh.seq, play);
        }
    }
    printf("box-sim: %llu blocks, played %u, underruns %u, late %u, dup %u\n",
           (unsigned long long)blocks, jb.played, jb.underruns, jb.rx_late, jb.rx_dup);
    net_close(s);
    return 0;
}
