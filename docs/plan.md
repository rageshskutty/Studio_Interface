# P4-Net 2i2 — ESP32-P4 Ethernet audio interface: engineering plan

Status: v1 plan, 2026-12-13. Live version with diagram and comments: https://claude.ai/artifact/RMq9QziXawRiS8tLzkfs2B

Two dynamic-mic inputs go straight into TLV320ADC6140 ADCs with no preamp. Ethernet carries the audio to the PC, and the vocal chain runs on the ESP32-P4 for wet monitoring of about 2 ms. Recording noise lands about 4–9 dB above a Scarlett 2i2 4th gen, which is below the room noise for close-miked vocals.

## 1. Targets

| Parameter | v1 target | Scarlett 2i2 4th gen |
| --- | --- | --- |
| Mic inputs | 2 × XLR, dynamic mics | 2 × combo |
| Gain range | 0–42 dB, 1 dB steps (in the ADC) | 69 dB |
| EIN, 150 Ω source | ≤ −118 dBu single channel; ≤ −123 dBu with 4-channel summing | −127 dBu (A-weighted) |
| Clip point, SM58 at 42 dB gain | about 119 dB SPL | — |
| Format | 48 kHz / 24-bit; 96 kHz later | up to 192 kHz |
| Outputs | 2 line + 1 headphone | 2 line + 1 headphone |
| Wet monitoring latency (on the box) | ≤ 2 ms | direct monitoring only, dry |
| PC round trip (Reaper) | ≤ 7 ms | depends on the driver |
| 48 V phantom | not in v1; room left on a daughterboard | yes |
| Link to the PC | 100 Mbit Ethernet, UDP; USB UAC2 fallback | USB 2.0 |

Fixed decisions:

- **No preamp in v1, but the board is preamp-ready.** The ADC inputs pass through a header, so a PGA2500 or THAT1512 daughterboard (plus phantom power) can be fitted later without rework.
- **Effects are rewritten in portable C.** VST binaries cannot run on RISC-V, so the VST3 plugin sends knob settings to the box (box mode) or runs the same C code itself (native mode).
- **Ethernet is galvanically isolated.** The magnetics break the ground path to the PC, which removes the hum loop common with USB interfaces.

## 2. Architecture

```
XLR x2 -> protection + preamp header -> ADC6140 x2 (clock master, TDM) -> ESP32-P4 (core1 DSP, core0 net) <-> Ethernet/UDP <-> PC (ASIO, Reaper, VST3)
                                                                            |
                                                                            v
                                                     PCM5122 DAC -> OPA1622 headphone amp -> headphones, 2 x line out
```

The ADC is the clock master for the whole box. The P4 processes each input block for the headphone mix and, at the same time, streams the dry and wet signals to the PC.

## 3. Analog front end

Per-input signal path:

1. XLR (pins 2/3 differential, pin 1 to chassis at the connector).
2. RF/ESD: common-mode choke, 470 pF from each leg to chassis, 100 pF across the pair, low-capacitance TVS diodes.
3. **Preamp header** (2 × 5 pins): mic ± out, ADC ± in, AGND, +12 V raw, spare. In v1 two jumpers link mic to ADC directly.
4. Coupling caps: 10 µF film or bipolar on **each** ADC input pin (fc ≈ 1.6 Hz at 10 kΩ).
5. TLV320ADC6140 differential input, gain set over I2C.

| Mode | ADC use | Input impedance | Expected EIN | Spare channels |
| --- | --- | --- | --- | --- |
| A, single | one chip: mic 1 on CH1, mic 2 on CH2 | 2.5 kΩ or 10 kΩ | about −118 to −120 dBu | CH3–4 for line or instrument |
| B, 4-channel summing | one chip per mic, all four inputs in parallel | 4 × 10 kΩ = 2.5 kΩ | about −123 to −125 dBu, measured | none |

- Lay out for mode B (two chips) and populate mode A first.
- MICBIAS off. 48 V phantom only arrives with a daughterboard.
- Hi-Z instrument input (v1.1): 1 MΩ OPA1642 buffer into a spare mode-A channel.
- ADCs within 50 mm of the XLRs, differential pairs together, analog ground joined to digital at one point under the ADCs.

## 4. Clocking, converters, outputs

- Low-jitter 24.576 MHz XO (512 × 48 kHz) drives MCLK to both ADC6140s and the PCM5122.
- ADC6140 #1 is the clock controller: BCLK 12.288 MHz (8 slots × 32 bit × 48 kHz) and FSYNC. ADC #2, the DAC and the P4 are targets.
- Shared TDM data line: ADC #1 slots 0–3, ADC #2 slots 4–7, each tri-stating outside its slots.
- P4 I2S RX and TX in target mode on the same BCLK/FSYNC.
- PCM5122 in TDM/DSP format on slots 0–1 of the P4's TX line. **Verify the slot-offset support in the register map before layout**; fallback: a second I2S TX on the same clocks.
- Line out: PCM5122 2.1 Vrms ground-centred, unbalanced in v1, DRV134 footprint per channel.
- Headphones: OPA1622 per side on ±10 V, gain ×2, 10 Ω build-out. Volume is digital (encoder, in the DSP).
- On-box monitor mixer: dry mic, wet mic and PC playback mix separately into the headphone and line buses.

## 5. Ethernet transport and PC driver

One UDP packet per DSP block (32 frames, 0.67 ms) each way over a direct cable. The PC sends one playback packet for each packet it receives, so it is locked to the box clock with no drift logic. About 8 Mbit/s in both directions uses under 10 % of the link.

- PHY: P4 EMAC over RMII to an IP101 PHY, 100 Mbit, direct cable, link-local or static IP.

| Direction | Channels | Payload per packet | Rate |
| --- | --- | --- | --- |
| Box → PC | mic 1 dry, mic 2 dry, wet L, wet R | 32 × 4 × 3 B = 384 B | about 5.3 Mbit/s incl. headers, 1,500 packets/s |
| PC → box | playback L/R | 32 × 2 × 3 B = 192 B | about 3.0 Mbit/s |

- Header 16 B: magic `"P4"` (u16), version (u8), channel count (u8), sequence (u32), sample index (u64). Little-endian.
- Box playback jitter buffer: 2 packets (1.33 ms); an underrun plays zeros and increments a counter.
- Control plane: WebSocket + JSON on its own port, found via mDNS (`_p4net._tcp`).
- Windows: console test client first, then an ASIO driver DLL (Steinberg ASIO SDK), MMCSS "Pro Audio" thread, NIC interrupt moderation off, 64-sample buffer.
- Fallback: USB 2.0 HS UAC2 via TinyUSB if Windows jitter stays above 2 ms.

## 6. DSP engine and VST3 plugin

Core 0: Ethernet, lwIP, control, meters. Core 1: audio DSP only, 32-sample blocks (0.67 ms) from I2S DMA. Budget on core 1: 7,500 cycles per sample at 48 kHz (ESP-IDF 5.3 runs the P4 at 360 MHz, not 400).

| Order | Module | Replaces in Reaper | Cycles/sample (estimate) |
| --- | --- | --- | --- |
| 1 | High-pass, 2nd order | — | 20 |
| 2 | Pitch correction, YIN + PSOLA (phase 7) | MAutoPitch | 4,000 |
| 3 | Dynamic EQ, 4 bands | TDR Nova | 300 |
| 4 | Compressor | TDR Kotelnikov | 100 |
| 5 | Saturation, 2× oversampled | Softube Saturation Knob | 250 |
| 6 | Static EQ, 5 bands | TDR VOS SlickEQ | 100 |
| 7 | De-esser | — | 120 |
| 8 | Reverb send, 8-line modulated FDN | Valhalla Supermassive | 1,500 |
| 9 | Limiter on the monitor bus | — | 80 |

- v1 without pitch correction: about 2,500 per channel, about 60 % of core 1 for two mics.
- Reverb delay lines (about 154 KB) in internal SRAM, not PSRAM. Biquads use esp-dsp P4 kernels where they exist.
- One portable C library (`dsp/`) builds for the P4, the host tests and the JUCE VST3 plugin.
- VST3 box mode mirrors parameters over WebSocket and passes audio through; native mode runs the same C code in the plugin. Presets are one JSON format shared by box and plugin.

## 7. Power

12 V / 1 A adapter in, under 2 W total.

| Rail | Source | Feeds |
| --- | --- | --- |
| 5 V | buck (TPS62130 class) | P4 board, PHY, digital LDOs |
| 3.3 V digital | LDO from 5 V | IOVDD, oscillator |
| 3.3 V analog ADC | TPS7A2033 | ADC6140 AVDD |
| 3.3 V analog DAC | separate TPS7A2033 | PCM5122 AVDD/CPVDD |
| ±10 V | isolated ±12 V module + TPS7A4901 / TPS7A3001 | OPA1622, DRV134 |
| 12 V raw | to the preamp header | daughterboard (makes its own ±5 V and 48 V) |

## 8. Latency budget

| Stage | Wet monitoring on box (ms) | PC round trip via Reaper (ms) |
| --- | --- | --- |
| ADC decimation filter, low-latency | 0.2 | 0.2 |
| Input block fill (32 frames) | 0.67 | 0.67 |
| DSP processing within the next block | 0.67 | — |
| Network + Windows receive jitter | — | 1.0 |
| ASIO input buffer, 64 samples | — | 1.33 |
| ASIO output buffer, 64 samples | — | 1.33 |
| Box playback jitter buffer, 2 packets | — | 1.33 |
| Output block (32 frames) | — | 0.67 |
| PCM5122 filter, low-latency | 0.1 | 0.1 |
| **Total** | **about 1.6** | **about 6.7** |

Filter delays are estimates until phase 2 measures them. A 128-sample ASIO buffer would take the round trip to about 9.3 ms; wet monitoring stays at 1.6 ms.

## 9. Phases and gates

See [phases.md](phases.md) for the gates and [../tasks/README.md](../tasks/README.md) for the task cards.

## 10. Risks and open decisions

| Risk | Effect | Mitigation |
| --- | --- | --- |
| Windows UDP jitter above 2 ms | round trip above 9 ms | MMCSS, interrupt moderation off, else USB UAC2 |
| ADC6140 EIN worse than −118 dBu | hiss on soft passages | mode B, else preamp daughterboard |
| PCM5122 lacks TDM slot offset | DAC can't share the TDM line | second I2S TX on the same clocks |
| Pitch correction exceeds core 1 | no live tuning on two mics | one channel only, or core 0 |
| No PTP/AES67 | no interop with AES67 gear | out of scope for v1 |

Open decisions:

- 48 kHz only, or add 96 kHz (halves DSP headroom).
- Input mode A or B: decided at gate G1.
- macOS/Linux over Ethernet, or rely on the USB fallback there.

## Sources

- TLV320ADC6140: https://www.ti.com/product/TLV320ADC6140 , datasheet SBAS992 https://ti.com/lit/pdf/SBAS992
- PGA2500: https://www.ti.com/product/PGA2500
- Scarlett 2i2 4th gen specs: https://us.focusrite.com/usb-audio-interfaces/scarlett-2i2-studio
