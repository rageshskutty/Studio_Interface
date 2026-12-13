# T10 — Output + power board (KiCad)

- Phase: 2
- Kind: hardware
- Depends on: T06
- Status: open

## Goal

PCM5122, 2 x OPA1622 headphone stage, DRV134 footprints, 12 V input, 5 V buck, TPS7A2033 x2, isolated +-12 V module with TPS7A4901/TPS7A3001 to +-10 V.

## Files

- hardware/out-board/ (KiCad 8)
- hardware/out-board/BOM.csv

## Tests

- [ ] ERC/DRC clean

## Acceptance

- [ ] rails measured on first article within 2 % of target, ripple logged
