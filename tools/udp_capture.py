"""Receive the phase-1 debug UDP stream (firmware/main/debug_udp.c) and write one WAV per slot.

Packet: u32 seq (LE) + 32 frames x nslots x int32 LE (24-bit data left-justified in 32 bits).
  python tools/udp_capture.py --port 47001 --slots 4 --seconds 10 --out capture
"""
import argparse, socket, struct
import numpy as np
import soundfile as sf

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=47001)
    ap.add_argument("--slots", type=int, default=4, help="number of slots selected by the firmware's slot_mask")
    ap.add_argument("--seconds", type=float, default=10)
    ap.add_argument("--fs", type=int, default=48000)
    ap.add_argument("--out", default="capture")
    a = ap.parse_args()
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4 << 20)
    s.bind(("0.0.0.0", a.port))
    s.settimeout(2.0)
    need = int(a.seconds * a.fs)
    frames, got, last, gaps = [], 0, None, 0
    while got < need:
        pkt, _ = s.recvfrom(65536)
        seq = struct.unpack_from("<I", pkt)[0]
        if last is not None and seq != (last + 1) & 0xFFFFFFFF:
            gaps += (seq - last - 1) & 0xFFFFFFFF
        last = seq
        d = np.frombuffer(pkt, dtype="<i4", offset=4).reshape(-1, a.slots)
        frames.append(d); got += d.shape[0]
    x = np.concatenate(frames)[:need].astype(np.float64) / 2 ** 31
    sf.write(f"{a.out}.wav", x, a.fs, subtype="PCM_24")
    print(f"wrote {a.out}.wav: {x.shape[1]} ch, {x.shape[0]/a.fs:.1f} s, sequence gaps: {gaps}")

if __name__ == "__main__":
    main()
