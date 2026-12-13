# Phases and gates

Each phase ends with a measured gate. A gate that fails stops the next phase until its mitigation is decided (see plan.md, section 10).

| Phase | Scope | Task cards | Gate | Pass criteria |
| --- | --- | --- | --- | --- |
| 1 | ADC bring-up on a breakout PCB | T01–T06 | G1 | EIN ≤ −118 dBu (150 Ω source, A-weighted, mode A); mode B measured; input mode chosen |
| 2 | Output stage and on-box passthrough | T07–T10 | G2 | loopback latency ≤ 2 ms; loopback THD+N ≤ −90 dB |
| 3 | DSP engine v1 | T11–T17 | G3 | two vocal chains ≤ 70 % of core 1; 0 overruns/underruns in 1 h |
| 4 | Ethernet streaming and control | T18–T21 | G4 | 0 dropouts in 1 h; p99 packet jitter ≤ 1 ms on Windows |
| 5 | ASIO driver | T22–T23 | G5 | Reaper round trip ≤ 7 ms measured; 1 h without glitches; else decide USB UAC2 fallback |
| 6 | VST3 plugin, box and native modes | T24–T25 | G6 | native vs box null ≤ −90 dB on the same preset |
| 7 | Finishing | backlog | — | pitch correction, Hi-Z input, enclosure, front-panel encoder |
| 8 | Optional preamp daughterboard | backlog | — | only if G1 noise is audible in the room test |

## Room noise test (decides phase 8)

Record a soft vocal passage plus 10 s of silence in the real room, apply the normal compression and make-up gain, and listen to the silence at monitoring level. Hiss audible above room noise (fan, traffic) means build the preamp daughterboard.

## EIN formula used at G1

```
EIN (dBu) = noise (dBFS, A-weighted RMS) + 8.24 − gain (dB)
```

8.24 dBu = 2 Vrms differential full scale of the ADC6140.
