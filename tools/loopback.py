"""Loopback latency and THD+N (gate G2, also used for G5).

Generate a test signal, play it out of the box, record it back, then analyse:
  python tools/loopback.py gen-latency out.wav           # 1 s log chirp after 0.5 s silence
  python tools/loopback.py latency sent.wav recorded.wav  # prints delay in samples and ms
  python tools/loopback.py gen-thdn out.wav --freq 1000 --level -1
  python tools/loopback.py thdn recorded.wav --freq 1000  # prints THD+N in dB
"""
import argparse
import numpy as np
import soundfile as sf
from scipy.signal import chirp, fftconvolve, iirnotch, butter, filtfilt, sosfiltfilt

FS = 48000

def gen_latency(path, fs=FS):
    t = np.arange(int(fs * 1.0)) / fs
    s = 0.5 * chirp(t, 50, t[-1], 20000, method="logarithmic")
    x = np.concatenate([np.zeros(fs // 2), s, np.zeros(fs // 2)])
    sf.write(path, x, fs, subtype="PCM_24")

def latency(sent, rec):
    """Delay of rec relative to sent, by cross-correlation with sub-sample (parabolic) refinement."""
    n = len(sent) + len(rec)
    c = fftconvolve(rec, sent[::-1], mode="full")
    k = int(np.argmax(np.abs(c)))
    if 0 < k < len(c) - 1:
        y0, y1, y2 = np.abs(c[k - 1:k + 2])
        frac = 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2) if (y0 - 2 * y1 + y2) != 0 else 0.0
    else:
        frac = 0.0
    return k - (len(sent) - 1) + frac

def gen_thdn(path, freq, level_db, fs=FS, secs=3.0):
    t = np.arange(int(fs * secs)) / fs
    sf.write(path, 10 ** (level_db / 20) * np.sin(2 * np.pi * freq * t), fs, subtype="PCM_24")

def thdn(x, fs, freq):
    """THD+N in dB: power after removing the fundamental (notch) over total power, 20 Hz-20 kHz."""
    x = x[int(0.5 * fs):]
    sos = butter(4, [20, min(20000, 0.45 * fs)], btype="band", fs=fs, output="sos")
    x = sosfiltfilt(sos, x)
    bn, an = iirnotch(freq, Q=5, fs=fs)
    r = filtfilt(bn, an, x)
    edge = int(0.5 * fs)   # the 20 Hz high-pass needs ~0.3 s to settle
    x, r = x[edge:-edge], r[edge:-edge]
    return 10 * np.log10(np.mean(r ** 2) / np.mean(x ** 2))

def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest="cmd", required=True)
    g = sp.add_parser("gen-latency"); g.add_argument("out")
    l = sp.add_parser("latency"); l.add_argument("sent"); l.add_argument("recorded"); l.add_argument("--channel", type=int, default=1)
    gt = sp.add_parser("gen-thdn"); gt.add_argument("out"); gt.add_argument("--freq", type=float, default=1000); gt.add_argument("--level", type=float, default=-1)
    t = sp.add_parser("thdn"); t.add_argument("recorded"); t.add_argument("--freq", type=float, default=1000); t.add_argument("--channel", type=int, default=1)
    a = ap.parse_args()
    if a.cmd == "gen-latency":
        gen_latency(a.out)
    elif a.cmd == "latency":
        s, fs = sf.read(a.sent, always_2d=True); r, fs2 = sf.read(a.recorded, always_2d=True)
        assert fs == fs2, "sample rates differ"
        d = latency(s[:, 0], r[:, a.channel - 1])
        print(f"latency: {d:.2f} samples = {1000 * d / fs:.3f} ms at {fs} Hz")
    elif a.cmd == "gen-thdn":
        gen_thdn(a.out, a.freq, a.level)
    elif a.cmd == "thdn":
        r, fs = sf.read(a.recorded, always_2d=True)
        print(f"THD+N: {thdn(r[:, a.channel - 1], fs, a.freq):.1f} dB")

if __name__ == "__main__":
    main()
