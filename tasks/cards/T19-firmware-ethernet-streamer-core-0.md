# T19 — Firmware Ethernet streamer (core 0)

- Phase: 4
- Kind: firmware
- Depends on: T18, T08
- Status: open

## Goal

Replace debug_udp with P4N: send 4 channels (dry1, dry2, wetL, wetR) per block; receive playback into a 2-packet jitter buffer; underrun counter.

## Files

- firmware/main/net_audio.c/.h
- lib/p4n/jitbuf.c/.h (portable SPSC jitter buffer)

## Interface

```c
esp_err_t net_audio_start(uint16_t port /*47000*/);
/* core 1 pushes each block into a lock-free ring; core 0 sends; recv path fills jitbuf read by core 1 */
typedef struct { uint32_t tx_pkts, rx_pkts, rx_late, rx_dup, underruns; } net_audio_stats_t;
```

## Tests

- [ ] host test of jitbuf: reorder, duplicate, loss handled; underrun plays zeros

## Acceptance

- [ ] no packet send from core 1; core 1 never blocks
