# T17 — On-target profiler + 1 h soak

- Phase: 3
- Kind: firmware
- Depends on: T08, T12, T13, T14, T15, T16
- Status: open

## Goal

Wire the full v1 chain on two channels into the pipeline, measure cycles per module with the cycle counter, and soak test.

## Files

- firmware/main/profile.c/.h
- docs/measurements/G3.md

## Interface

```c
void profile_begin(int slot); void profile_end(int slot); void profile_dump(void);  /* min/avg/max cycles per block per slot */
```

## Tests

- [ ] profile_dump prints per-module cycles; totals within 10 % of the sum

## Acceptance

- [ ] G3: two chains <= 70 % of core 1 at worst case; 0 overruns in 1 h

## Notes

Gate G3 lives here.
