# Task cards

One card = one PR. A card lists its files, the exact interface, the tests and the acceptance checks, so it can be executed without the full plan in context. Update `task_state.json` (open -> in_progress -> done) in the same PR.

| ID | Phase | Title | Depends on | Status |
| --- | --- | --- | --- | --- |
| [T01](cards/T01-repo-skeleton-and-build-system.md) | 1 | Repo skeleton and build system | — | done-host (firmware CI build runs on first push) |
| [T02](cards/T02-adc6140-driver-register-table-config.md) | 1 | ADC6140 driver (register table + config) | T01 | blocked: needs SBAS992 register tables |
| [T03](cards/T03-p4-i2s-tdm-rx-in-target-mode.md) | 1 | P4 I2S TDM RX in target mode | T01 | code-complete, needs hardware |
| [T04](cards/T04-udp-raw-capture-dump-pc-receiver.md) | 1 | UDP raw capture dump + PC receiver | T03 | code-complete, needs hardware |
| [T05](cards/T05-ein-noise-measurement-tool.md) | 1 | EIN / noise measurement tool | T04 | done |
| [T06](cards/T06-adc-breakout-pcb-kicad.md) | 1 | ADC breakout PCB (KiCad) | — | open (KiCad) |
| [T07](cards/T07-pcm5122-driver-tdm-target.md) | 2 | PCM5122 driver (TDM target) | T01 | blocked: needs SLAS764 register tables |
| [T08](cards/T08-core-1-audio-pipeline-passthrough-mixer.md) | 2 | Core-1 audio pipeline: passthrough + mixer | T03, T07 | done-host (mixer); firmware pipeline code-complete |
| [T09](cards/T09-loopback-latency-and-thd-n-tool.md) | 2 | Loopback latency and THD+N tool | T08 | done |
| [T10](cards/T10-output-power-board-kicad.md) | 2 | Output + power board (KiCad) | T06 | open (KiCad) |
| [T11](cards/T11-dsp-framework-module-api-smoothing-presets.md) | 3 | DSP framework: module API, smoothing, presets | T01 | done |
| [T12](cards/T12-biquad-high-pass-and-5-band-static-eq.md) | 3 | Biquad, high-pass and 5-band static EQ | T11 | done |
| [T13](cards/T13-compressor-de-esser-limiter.md) | 3 | Compressor, de-esser, limiter | T11, T12 | done |
| [T14](cards/T14-dynamic-eq-4-bands.md) | 3 | Dynamic EQ, 4 bands | T12, T13 | done |
| [T15](cards/T15-saturation-2x-oversampled.md) | 3 | Saturation, 2x oversampled | T11 | done with deviation (10 kHz alias -56 dBFS, see G3.md) |
| [T16](cards/T16-fdn-reverb-8-lines-modulated.md) | 3 | FDN reverb (8 lines, modulated) | T11 | done |
| [T17](cards/T17-on-target-profiler-1-h-soak.md) | 3 | On-target profiler + 1 h soak | T08, T12, T13, T14, T15, T16 | code-complete, needs hardware |
| [T18](cards/T18-p4n-protocol-library.md) | 4 | P4N protocol library | T01 | done |
| [T19](cards/T19-firmware-ethernet-streamer-core-0.md) | 4 | Firmware Ethernet streamer (core 0) | T18, T08 | code-complete; jitbuf done; verified with box-sim |
| [T20](cards/T20-pc-console-client-windows-linux.md) | 4 | PC console client (Windows/Linux) | T18 | done-linux (simulator); Windows run pending |
| [T21](cards/T21-control-plane-websocket-json-mdns.md) | 4 | Control plane: WebSocket JSON + mDNS | T11, T19 | code-complete, needs hardware |
| [T22](cards/T22-windows-asio-driver.md) | 5 | Windows ASIO driver | T20 | open |
| [T23](cards/T23-reaper-round-trip-measurement.md) | 5 | Reaper round-trip measurement | T22, T09 | open (needs T22 + hardware) |
| [T24](cards/T24-juce-vst3-plugin-native-mode.md) | 6 | JUCE VST3 plugin, native mode | T11, T12, T13, T14, T15, T16 | open |
| [T25](cards/T25-vst3-box-mode-parameter-sync.md) | 6 | VST3 box mode (parameter sync) | T21, T24 | open |

Rules:

- Register values come only from the datasheets, each with a page reference. A missing value is an open question in the PR, never a guess.
- `lib/` is portable C11: no ESP-IDF headers, no malloc in any process path.
- Every gate result goes into `docs/measurements/G<n>.md` with the raw files or logs it came from.
