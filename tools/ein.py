"""Noise and EIN from a WAV capture (gate G1).

  python tools/ein.py capture.wav --gain-db 42 [--fs-dbu 8.24] [--sum 1,2,3,4] [--skip-s 0.5]

Reports per channel: unweighted and A-weighted RMS noise (dBFS) and EIN (dBu),
EIN = noise_dBFS + fs_dBu - gain_dB. With --sum the listed channels (1-based)
are averaged first, as the ADC6140's summing mode would do.
"""
import argparse
import numpy as np
import soundfile as sf
from aweight import a_weighted_power

def dbfs_rms(x):
    """RMS in dBFS, sine-referenced: a full-scale sine reads 0 dBFS."""
    r = np.sqrt(np.mean(np.square(x)))
    return 20 * np.log10(max(r, 1e-15) * np.sqrt(2))

def analyse(x, fs, gain_db, fs_dbu, settle):
    x = x[settle:]
    x = x - np.mean(x)
    nu = dbfs_rms(x)
    na = 10 * np.log10(max(a_weighted_power(x, fs), 1e-30) * 2)   # sine-referenced, like dbfs_rms
    # dBFS here is sine-referenced; the ADC full scale of 2 Vrms = fs_dbu, so RMS dBu = dBFS + fs_dbu
    return nu, na, na + fs_dbu - gain_db

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("wav")
    ap.add_argument("--gain-db", type=float, required=True)
    ap.add_argument("--fs-dbu", type=float, default=8.24, help="input level in dBu that gives 0 dBFS at 0 dB gain")
    ap.add_argument("--sum", type=str, default=None, help="channels to average, e.g. 1,2,3,4")
    ap.add_argument("--skip-s", type=float, default=0.5, help="seconds to skip (filter settle, start-up)")
    a = ap.parse_args()
    x, fs = sf.read(a.wav, always_2d=True)
    settle = int(a.skip_s * fs)
    print(f"{a.wav}: {x.shape[1]} ch, {fs} Hz, {x.shape[0]/fs:.1f} s, gain {a.gain_db} dB")
    print("ch      noise dBFS   noise dBFS(A)   EIN dBu(A)")
    for c in range(x.shape[1]):
        nu, na, ein = analyse(x[:, c], fs, a.gain_db, a.fs_dbu, settle)
        print(f"{c+1:<6}  {nu:10.2f}   {na:12.2f}   {ein:10.2f}")
    if a.sum:
        idx = [int(s) - 1 for s in a.sum.split(",")]
        nu, na, ein = analyse(np.mean(x[:, idx], axis=1), fs, a.gain_db, a.fs_dbu, settle)
        print(f"sum{a.sum}  {nu:10.2f}   {na:12.2f}   {ein:10.2f}")

if __name__ == "__main__":
    main()
