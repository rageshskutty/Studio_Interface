# T09 — Loopback latency and THD+N tool

- Phase: 2
- Kind: tool
- Depends on: T08
- Status: open

## Goal

Measure on-box latency (line out -> line in loopback) and THD+N.

## Files

- tools/loopback.py
- docs/measurements/G2.md

## Interface

```
python tools/loopback.py --mode latency   # MLS/chirp, cross-correlation, prints ms
python tools/loopback.py --mode thdn --freq 1000 --level -1
```

## Tests

- [ ] synthetic test: delayed copy by 77 samples reports 1.604 ms +-1 sample

## Acceptance

- [ ] G2 results recorded: latency <= 2 ms, THD+N <= -90 dB

## Notes

Gate G2 lives here.
