# T21 — Control plane: WebSocket JSON + mDNS

- Phase: 4
- Kind: firmware
- Depends on: T11, T19
- Status: open

## Goal

esp_http_server WebSocket on port 80 /ws; messages set gains, mixer, module params, load/save presets; meters pushed at 20 Hz. mDNS service _p4net._tcp.

## Files

- firmware/main/control.c/.h
- docs/control-protocol.md

## Interface

```c
{"op":"set","path":"ch1.comp.threshold_db","value":-18}
{"op":"preset.load","name":"vocal-1"}
{"op":"meters"}  -> {"ch1":{"peak":-12.1,"rms":-20.3,"gr":3.2},...}
```

## Tests

- [ ] invalid path -> error reply, nothing applied

## Acceptance

- [ ] round trip set -> audible change < 50 ms
