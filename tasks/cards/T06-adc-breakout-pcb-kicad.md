# T06 — ADC breakout PCB (KiCad)

- Phase: 1
- Kind: hardware
- Depends on: none
- Status: open

## Goal

Two-layer board: 2 x XLR, protection, preamp headers, 2 x TLV320ADC6140 (mode B layout, mode A population), 24.576 MHz XO, TPS7A2033 AVDD, header to the P4 board.

## Files

- hardware/adc-board/ (KiCad 8 project)
- hardware/adc-board/BOM.csv
- hardware/adc-board/README.md (jumper/0 ohm options for mode A/B, 2.5k/10k)

## Tests

- [ ] ERC/DRC clean
- [ ] BOM has an LCSC or robu.in/Mouser part number per line

## Acceptance

- [ ] Gerbers ready for LionCircuits
- [ ] plan.md section 3 rules followed (ADC within 50 mm of XLR, single-point ground)
