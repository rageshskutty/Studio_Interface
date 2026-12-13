/* p4n-client: answers every capture packet from the box with one playback
 * packet (sine or loopback of mic 1), and measures arrival jitter and loss (gate G4).
 *
 *   p4n-client --ip 192.168.77.2 [--port 47000] [--mode sine|loop] [--seconds 3600] [--hist jitter.csv]
 */
#include "net.h"
#include "p4n.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define FRAMES 32
#define CAP_CH 4
#define PLAY_CH 2
#define HIST_BINS 400          /* 25 us bins, 0..10 ms */
#define HIST_US 25

int main(int argc, char **argv)
{
    const char *ip = "192.168.77.2", *hist_path = NULL;
    int port = 47000, loop = 0; double secs = 10;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--ip") && i + 1 < argc) ip = argv[++i];
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--mode") && i + 1 < argc) loop = !strcmp(argv[++i], "loop");
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) secs = atof(argv[++i]);
        else if (!strcmp(argv[i], "--hist") && i + 1 < argc) hist_path = argv[++i];
        else { fprintf(stderr, "usage: %s --ip A.B.C.D [--port N] [--mode sine|loop] [--seconds S] [--hist file.csv]\n", argv[0]); return 2; }
    }
    if (net_init()) { fprintf(stderr, "net init failed\n"); return 1; }
    sock_t s = net_udp_bind((uint16_t)port);
    if (s == SOCK_BAD) { fprintf(stderr, "bind %d failed\n", port); return 1; }
    net_set_timeout_ms(s, 500);
    struct sockaddr_in box; net_addr(&box, ip, (uint16_t)port);
    raise_thread_priority();

    static uint32_t hist[HIST_BINS + 1];
    uint8_t rx[2048], tx[2048];
    int32_t cap[FRAMES * P4N_MAX_CH], play[FRAMES * PLAY_CH];
    p4n_hdr_t h, th = { P4N_MAGIC, P4N_VERSION, PLAY_CH, 0, 0 };
    uint64_t t_end = 0, t_last = 0, pkts = 0, lost = 0, bad = 0, timeouts = 0;
    uint32_t last_seq = 0; int have_seq = 0;
    double ph = 0, max_dt = 0;
    printf("listening on :%d for box %s, mode %s, %.0f s\n", port, ip, loop ? "loop" : "sine", secs);
    for (;;) {
        struct sockaddr_in from;
        int n = net_recvfrom(s, rx, sizeof rx, &from);
        uint64_t t = now_us();
        if (n < 0) { if (pkts) timeouts++; if (t_end && t > t_end) break; continue; }
        int nf = p4n_unpack(rx, (size_t)n, &h, cap, FRAMES);
        if (nf != FRAMES) { bad++; continue; }
        if (!t_end) t_end = t + (uint64_t)(secs * 1e6);
        if (have_seq && h.seq != last_seq + 1) lost += (uint32_t)(h.seq - last_seq - 1);
        last_seq = h.seq; have_seq = 1;
        if (t_last) {
            double dt = (double)(t - t_last);
            if (dt > max_dt) max_dt = dt;
            int b = (int)(dt / HIST_US); hist[b > HIST_BINS ? HIST_BINS : b]++;
        }
        t_last = t; pkts++;
        for (int i = 0; i < FRAMES; i++) {
            int32_t v = loop ? cap[i * h.nch] : (int32_t)(0.25 * 8388607.0 * sin(ph));
            ph += 2 * 3.14159265358979 * 1000.0 / 48000.0;
            play[2 * i] = play[2 * i + 1] = v;
        }
        th.seq++; th.sample_index = h.sample_index;
        int len = p4n_pack(tx, sizeof tx, &th, play, FRAMES);
        net_sendto(s, tx, (size_t)len, &from);
        if (t > t_end) break;
    }
    /* percentiles of inter-arrival time */
    uint64_t tot = 0; for (int i = 0; i <= HIST_BINS; i++) tot += hist[i];
    double p50 = 0, p99 = 0, p999 = 0; uint64_t acc = 0;
    for (int i = 0; i <= HIST_BINS; i++) {
        acc += hist[i];
        double us = (i + 0.5) * HIST_US;
        if (!p50 && acc >= tot * 0.5) p50 = us;
        if (!p99 && acc >= tot * 0.99) p99 = us;
        if (!p999 && acc >= tot * 0.999) p999 = us;
    }
    double nominal = 1e6 * FRAMES / 48000.0;
    printf("packets %llu, lost %llu, malformed %llu, timeouts %llu\n",
           (unsigned long long)pkts, (unsigned long long)lost, (unsigned long long)bad, (unsigned long long)timeouts);
    printf("inter-arrival: nominal %.0f us, p50 %.0f, p99 %.0f, p99.9 %.0f, max %.0f us\n", nominal, p50, p99, p999, max_dt);
    printf("p99 jitter (p99 - nominal): %.0f us -> G4 %s\n", p99 - nominal, (lost == 0 && p99 - nominal <= 1000) ? "PASS" : "FAIL");
    if (hist_path) {
        FILE *f = fopen(hist_path, "w");
        if (f) { fprintf(f, "us,count\n"); for (int i = 0; i <= HIST_BINS; i++) fprintf(f, "%d,%u\n", i * HIST_US, hist[i]); fclose(f); }
    }
    net_close(s);
    return lost == 0 ? 0 : 1;
}
