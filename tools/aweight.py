"""IEC 61672-1 A-weighting as a digital filter (bilinear transform of the analog prototype)."""
import numpy as np
from scipy.signal import bilinear_zpk, zpk2sos, sosfilt

F1, F2, F3, F4 = 20.598997, 107.65265, 737.86223, 12194.217
A1000 = 1.9997  # dB normalisation so that the response is 0 dB at 1 kHz

def a_weight_db(f):
    """Analog A-weighting response in dB at frequencies f (Hz)."""
    f = np.asarray(f, dtype=float)
    f2 = f * f
    ra = (F4 ** 2 * f2 ** 2) / ((f2 + F1 ** 2) * np.sqrt((f2 + F2 ** 2) * (f2 + F3 ** 2)) * (f2 + F4 ** 2))
    return 20 * np.log10(ra) + A1000

def a_weight_sos(fs):
    z = [0, 0, 0, 0]
    p = [-2 * np.pi * F1] * 2 + [-2 * np.pi * F4] * 2 + [-2 * np.pi * F2, -2 * np.pi * F3]
    k = (2 * np.pi * F4) ** 2 * 10 ** (A1000 / 20)
    zd, pd, kd = bilinear_zpk(z, p, k, fs)
    return zpk2sos(zd, pd, kd)

def a_weight(x, fs):
    return sosfilt(a_weight_sos(fs), x, axis=0)


def a_weighted_power(x, fs):
    """Mean power of x after exact A-weighting, applied in the frequency domain
    (no bilinear-transform warping near Nyquist)."""
    x = np.asarray(x, dtype=float)
    n = len(x)
    X = np.fft.rfft(x * np.hanning(n))
    f = np.fft.rfftfreq(n, 1 / fs)
    w = np.zeros_like(f); nz = f > 0
    w[nz] = 10 ** (a_weight_db(f[nz]) / 10)
    p = np.abs(X) ** 2 * w
    p[1:-1] *= 2  # one-sided
    return p.sum() / (n * np.sum(np.hanning(n) ** 2))
