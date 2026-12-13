"""Self-tests for the measurement tools: python -I tools/test_tools.py (run from repo root)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from scipy.signal import sosfreqz
from aweight import a_weight_db, a_weight_sos
from ein import dbfs_rms, analyse
from loopback import latency, thdn

fails = 0
def check(ok, msg):
    global fails
    print(("ok   " if ok else "FAIL ") + msg)
    fails += 0 if ok else 1

# IEC 61672-1 table (class 1 nominal), Hz: dB
iec = {31.5: -39.4, 63: -26.2, 125: -16.1, 250: -8.6, 500: -3.2, 1000: 0.0, 2000: 1.2, 4000: 1.0, 8000: -1.1, 16000: -6.6}
# the IEC table uses nominal frequencies and 0.1 dB rounding, so 0.15 dB is the honest tolerance
worst_a = max(abs(a_weight_db(f) - v) for f, v in iec.items())
check(worst_a < 0.15, f"A-weighting vs IEC 61672 table, worst {worst_a:.3f} dB")
from aweight import a_weighted_power
for f0, want in ((1000, 0.0), (100, -19.1), (10000, -2.5)):
    tone = np.sin(2 * np.pi * f0 * np.arange(48000 * 2) / 48000)
    got = 10 * np.log10(a_weighted_power(tone, 48000) * 2)
    check(abs(got - want) < 0.15, f"A-weighted {f0} Hz full-scale sine: {got:.2f} dB (IEC {want})")

rng = np.random.default_rng(1)
fs = 48000
x = rng.standard_normal(fs * 10)
x *= 10 ** (-100 / 20) / np.sqrt(2) / np.sqrt(np.mean(x ** 2))   # -100 dBFS sine-referenced RMS
check(abs(dbfs_rms(x) + 100) < 0.3, f"-100 dBFS noise reads {dbfs_rms(x):.2f}")
sine = np.sin(2 * np.pi * 997 * np.arange(fs) / fs)
check(abs(dbfs_rms(sine)) < 0.01, f"full-scale sine reads {dbfs_rms(sine):.3f} dBFS")
_, _, ein = analyse(x, fs, 42, 8.24, fs // 2)
print(f"     EIN of -100 dBFS white noise at 42 dB gain: {ein:.1f} dBu(A)")

s = rng.standard_normal(fs)
r = np.concatenate([np.zeros(77), s])[:fs] + 1e-3 * rng.standard_normal(fs)
d = latency(s, r)
check(abs(d - 77) < 0.5, f"latency of a 77-sample delay: {d:.2f} samples = {1000 * d / fs:.3f} ms")

t = np.arange(fs * 3) / fs
y = np.sin(2 * np.pi * 1000 * t) + 10 ** (-90 / 20) * np.sin(2 * np.pi * 3000 * t)
v = thdn(y, fs, 1000)
check(abs(v + 90) < 1.5, f"THD+N with a -90 dB 3rd harmonic reads {v:.1f} dB")
sys.exit(1 if fails else 0)
