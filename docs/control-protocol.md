# Control protocol (WebSocket JSON)

`ws://p4net.local/ws` (mDNS service `_p4net._tcp`, port 80). One JSON object per text frame; every request gets one reply frame. Implementation: `firmware/main/control.c`.

| Request | Reply |
| --- | --- |
| `{"op":"set","path":"ch1.comp.threshold_db","value":-18}` | `{"ok":true}` or `{"ok":false,"error":...,"path":...}` |
| `{"op":"meters"}` | `{"in":[dB,dB],"out":[dB,dB],"gr":[dB,dB]}` (peak, decaying) |
| `{"op":"stats"}` | blocks, I2S over/underruns, packets, playback underruns/late, capture drops |
| `{"op":"preset.apply","preset":{...}}` | applies a preset (schema/preset.schema.json) to both channels |

Meters are polled (the plugin asks 20 times a second) rather than pushed; this keeps the server stateless.

## Paths for `set`

| Path | Value |
| --- | --- |
| `ch1.gain_db`, `ch2.gain_db` | ADC gain 0–42 dB (needs T02) |
| `chN.pan` | −1 … +1 |
| `chN.send_db` | reverb send level |
| `chN.hpf.freq_hz`, `.q` | |
| `chN.comp.threshold_db`, `.ratio`, `.knee_db`, `.attack_ms`, `.release_ms`, `.makeup_db`, `.rms_mix` | |
| `chN.sat.drive_db`, `.asym`, `.mix`, `.tone_hz`, `.out_db` | |
| `chN.deess.freq_hz`, `.q`, `.threshold_db`, `.ratio`, `.range_db`, `.attack_ms`, `.release_ms` | |
| `chN.eq.b<0-4>.type`, `.freq_hz`, `.q`, `.gain_db` | type = biquad_type_t number |
| `chN.dyneq.b<0-3>.type`, `.freq_hz`, `.q`, `.gain_db`, `.threshold_db`, `.ratio`, `.attack_ms`, `.release_ms`, `.range_db` | |
| `chN.<module>.<number>` | raw parameter ID from lib/dsp/modules.h |
| `reverb.predelay_ms`, `.size`, `.decay_s`, `.damp_hz`, `.mod_depth`, `.mod_rate_hz`, `.width` | |
| `mix.wet_db`, `mix.play_db`, `mix.dry1_db`, `mix.dry2_db` | headphone mix |
| `out.ceiling_db` | monitor limiter ceiling |
