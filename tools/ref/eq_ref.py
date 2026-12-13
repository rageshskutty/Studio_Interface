"""Reference impulse responses for lib/dsp/biquad.c (RBJ cookbook, double precision, scipy.signal.lfilter).
Writes host/vectors/eq_ref.txt: one design per line: type fs f0 q gain_db h0 ... h255
Type numbers follow biquad_type_t."""
import numpy as np
from scipy.signal import lfilter
import sys, os

LP, HP, BP, NOTCH, PEAK, LS, HS = 1, 2, 3, 4, 5, 6, 7

def rbj(t, fs, f0, q, g):
    A = 10 ** (g / 40); w0 = 2 * np.pi * f0 / fs; cw, sw = np.cos(w0), np.sin(w0); al = sw / (2 * q)
    if t == LP:  b = [(1-cw)/2, 1-cw, (1-cw)/2]; a = [1+al, -2*cw, 1-al]
    elif t == HP: b = [(1+cw)/2, -(1+cw), (1+cw)/2]; a = [1+al, -2*cw, 1-al]
    elif t == BP: b = [al, 0, -al]; a = [1+al, -2*cw, 1-al]
    elif t == NOTCH: b = [1, -2*cw, 1]; a = [1+al, -2*cw, 1-al]
    elif t == PEAK: b = [1+al*A, -2*cw, 1-al*A]; a = [1+al/A, -2*cw, 1-al/A]
    elif t in (LS, HS):
        sa = 2*np.sqrt(A)*al; s = 1 if t == LS else -1
        b = [A*((A+1)-s*(A-1)*cw+sa), s*2*A*((A-1)-s*(A+1)*cw), A*((A+1)-s*(A-1)*cw-sa)]
        a = [(A+1)+s*(A-1)*cw+sa, -s*2*((A-1)+s*(A+1)*cw), (A+1)+s*(A-1)*cw-sa]
    return np.array(b)/a[0], np.array(a)/a[0]

designs = [(LP,48000,1000,0.707,0),(LP,48000,8000,2,0),(HP,48000,80,0.707,0),(HP,48000,30,0.5,0),
           (BP,48000,6500,1.5,0),(BP,48000,300,4,0),(NOTCH,48000,1000,5,0),(NOTCH,48000,60,10,0),
           (PEAK,48000,3000,1,6),(PEAK,48000,250,2,-9),(PEAK,48000,12000,0.7,3),(PEAK,48000,100,0.5,-12),
           (LS,48000,120,0.707,4),(LS,48000,300,0.5,-6),(HS,48000,8000,0.707,3),(HS,48000,5000,1,-5),
           (PEAK,96000,10000,3,9),(LP,96000,20000,0.707,0),(HS,44100,10000,0.707,6),(PEAK,44100,1000,10,-18)]
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "../../host/vectors/eq_ref.txt")
x = np.zeros(256); x[0] = 1
with open(out, "w") as f:
    for t, fs, f0, q, g in designs:
        b, a = rbj(t, fs, f0, q, g)
        h = lfilter(b, a, x)
        f.write(" ".join([str(t), str(fs), str(f0), str(q), str(g)] + ["%.9e" % v for v in h]) + "\n")
print("wrote", len(designs), "designs to", out)
