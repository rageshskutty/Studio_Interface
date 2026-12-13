# T05 — EIN / noise measurement tool

- Phase: 1
- Kind: tool
- Depends on: T04
- Status: open

## Goal

Compute A-weighted RMS noise in dBFS and EIN in dBu from a WAV; report per channel and for summed channels (mode B emulation in software as a cross-check).

## Files

- tools/ein.py
- docs/measurements/G1.md (procedure + results table)

## Interface

```
python tools/ein.py capture.wav --gain-db 42 --fs-dbu 8.24 [--sum 1,2,3,4]
# prints: channel, noise_dbfs_a, ein_dbu_a, noise_dbfs_unweighted
```

## Tests

- [ ] A-weighting filter matches IEC 61672 table within 0.5 dB at 31.5 Hz..16 kHz (unit test with generated sines)
- [ ] known -100 dBFS white noise reads -100 +-0.3 dBFS unweighted

## Acceptance

- [ ] G1 table filled for mode A at 30/36/42 dB gain with a 150 ohm source; mode B measured on the second chip; decision recorded

## Notes

Gate G1 lives here.
