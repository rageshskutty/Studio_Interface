#include "test.h"
#include "chain.h"
#include "modules.h"
#include <string.h>
#include <stdlib.h>
#include <complex.h>

#define N 16384
static double complex X[N];
static void fft(double complex *a, int n)
{
    for (int i = 1, j = 0; i < n; i++) { int bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { double complex t = a[i]; a[i] = a[j]; a[j] = t; } }
    for (int len = 2; len <= n; len <<= 1) {
        double complex w = cexp(-2 * M_PI * I / len);
        for (int i = 0; i < n; i += len) { double complex u = 1; for (int k = 0; k < len / 2; k++) { double complex x = a[i + k], y = a[i + k + len / 2] * u; a[i + k] = x + y; a[i + k + len / 2] = x - y; u *= w; } }
    }
}
static uint8_t arena[16384];

/* Worst alias component (dBFS) for a sine on bin `bin`, drive dB. */
static double alias_db(int bin, float drive)
{
    const dsp_module_vt *m[] = { &mod_sat_vt };
    dsp_chain_t c; dsp_chain_init(&c, m, 1, 48000, arena, sizeof arena);
    dsp_chain_set(&c, 0, SAT_DRIVE, drive); dsp_chain_set(&c, 0, SAT_ASYM, 0);
    dsp_chain_set(&c, 0, SAT_TONE_HZ, 20000); dsp_chain_set(&c, 0, SAT_MIX, 1);
    static float y[N + 4096];
    double w = 2 * M_PI * bin / N;
    for (int k = 0; k < (N + 4096) / DSP_BLOCK; k++) {
        float b[DSP_BLOCK];
        for (int i = 0; i < DSP_BLOCK; i++) b[i] = 0.5f * (float)sin(w * (k * DSP_BLOCK + i));
        dsp_chain_process(&c, b, DSP_BLOCK);
        memcpy(y + k * DSP_BLOCK, b, sizeof b);
    }
    double wsum = 0;
    for (int i = 0; i < N; i++) {
        double win = 0.35875 - 0.48829 * cos(2 * M_PI * i / N) + 0.14128 * cos(4 * M_PI * i / N) - 0.01168 * cos(6 * M_PI * i / N);
        X[i] = y[4096 + i] * win; wsum += win;
    }
    fft(X, N);
    double worst = -300;
    for (int k = 8; k < N / 2; k++) {
        int harmonic = 0;
        for (int h = 1; h * bin < N / 2 + 8; h++) if (abs(k - h * bin) <= 4) harmonic = 1;
        if (harmonic) continue;
        double db = 20 * log10(2 * cabs(X[k]) / wsum + 1e-30);
        if (db > worst) worst = db;
    }
    return worst;
}

int main(void)
{
    /* mix = 0 -> output is the input delayed by the reported latency, bit-exact */
    const dsp_module_vt *m[] = { &mod_sat_vt };
    dsp_chain_t c; dsp_chain_init(&c, m, 1, 48000, arena, sizeof arena);
    dsp_chain_set(&c, 0, SAT_MIX, 0);
    int lat = dsp_chain_latency(&c);
    static float in[DSP_BLOCK * 20], out[DSP_BLOCK * 20];
    for (int i = 0; i < DSP_BLOCK * 20; i++) in[i] = (float)sin(i * 0.37) * 0.8f;
    for (int k = 0; k < 20; k++) { memcpy(out + k * DSP_BLOCK, in + k * DSP_BLOCK, sizeof(float) * DSP_BLOCK); dsp_chain_process(&c, out + k * DSP_BLOCK, DSP_BLOCK); }
    int exact = 1; for (int i = lat; i < DSP_BLOCK * 20; i++) exact &= out[i] == in[i - lat];
    CHECK(exact, "mix=0 is bit-exact dry delayed by %d", lat);
    CHECK(lat == 15, "latency %d samples", lat);

    /* aliasing (measured, see docs/measurements/G3.md) */
    double a1 = alias_db(341, 12), a10 = alias_db(3413, 12), a3 = alias_db(1031, 12);
    printf("  alias worst: 1 kHz %.1f dBFS, 3 kHz %.1f dBFS, 10 kHz %.1f dBFS (drive +12 dB, -6 dBFS sine)\n", a1, a3, a10);
    CHECK(a1 < -80, "1 kHz alias %g", a1);
    CHECK(a3 < -65, "3 kHz alias %g", a3);
    CHECK(a10 < -45, "10 kHz alias %g", a10);
    TEST_END();
}
