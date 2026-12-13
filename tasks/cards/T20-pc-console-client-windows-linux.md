# T20 — PC console client (Windows/Linux)

- Phase: 4
- Kind: pc
- Depends on: T18
- Status: open

## Goal

C++ console app: receives P4N, answers each packet with a playback packet (sine or loopback), logs jitter histogram and dropouts.

## Files

- pc/p4n-client/ (CMake, Windows + Linux)
- docs/measurements/G4.md

## Interface

```
p4n-client --ip 192.168.77.2 --port 47000 --mode {sine,loop} --seconds 3600 --hist jitter.csv
```

## Tests

- [ ] sequence gap detection unit-tested with the p4n lib

## Acceptance

- [ ] G4: 0 dropouts in 1 h; p99 inter-arrival jitter <= 1 ms on the Windows laptop

## Notes

Gate G4 lives here. Set the receive thread to MMCSS 'Pro Audio' on Windows.
