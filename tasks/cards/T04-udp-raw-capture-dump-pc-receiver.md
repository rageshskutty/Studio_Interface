# T04 — UDP raw capture dump + PC receiver

- Phase: 1
- Kind: firmware+tool
- Depends on: T03
- Status: open

## Goal

Stream selected RX slots to the PC so ADC noise can be analysed. Temporary debug path, replaced by P4N in phase 4.

## Files

- firmware/main/debug_udp.c/.h (Ethernet up via esp_eth with IP101, static IP 192.168.77.2)
- tools/udp_capture.py: listens on UDP 47001, writes a 24-bit WAV per slot

## Interface

```c
esp_err_t debug_udp_start(const char *dest_ip, uint16_t port, uint8_t slot_mask);
/* packet = u32 seq + AUDIO_BLOCK frames of the selected slots as int32 LE */
```

## Tests

- [ ] udp_capture.py reports 0 sequence gaps over 60 s
- [ ] a 1 kHz tone into CH1 shows up at the right level in the WAV

## Acceptance

- [ ] WAV of 10 s silence and 10 s tone attached to the PR
