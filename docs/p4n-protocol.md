# P4N audio protocol, version 1

UDP, one packet per audio block (32 frames at 48 kHz = 0.667 ms). The box is the clock master. The PC sends exactly one playback packet for every capture packet it receives.

| Port | Direction | Content |
| --- | --- | --- |
| 47000/udp | box → PC | capture: 4 channels (mic 1 dry, mic 2 dry, wet L, wet R) |
| 47000/udp | PC → box | playback: 2 channels (L, R) |
| 80/tcp, path /ws | both | control (WebSocket JSON), see control-protocol.md |

## Packet layout (all little-endian)

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0 | 2 | magic | 0x3450, bytes 50 34 ("P4") |
| 2 | 1 | version | 1 |
| 3 | 1 | nch | channels, 1..16 |
| 4 | 4 | seq | +1 per packet per direction, wraps |
| 8 | 8 | sample_index | index of the first frame (capture: box audio clock; playback: echo of the capture packet it answers) |
| 16 | 3 × nch × frames | samples | interleaved, signed 24-bit, little-endian, packed |

The frame count is not sent: frames = (length − 16) / (3 × nch). A packet whose payload is not whole frames is rejected.

Example header, 4 channels, seq 7, sample index 224:

```
50 34 01 04 07 00 00 00 e0 00 00 00 00 00 00 00
```

## Rules

- Capture packets: 32 frames × 4 ch = 384 B payload, 400 B total, 1500 packets/s.
- Playback packets: 32 frames × 2 ch = 192 B payload, 208 B total.
- The box plays playback packets through a jitter buffer (`lib/p4n/jitbuf.c`), 2 packets deep by default. Missing packets play as zeros and count as underruns; late and duplicate packets are dropped and counted.
- Implementation: `lib/p4n/p4n.c`, tested in `host/test_p4n.c` (round trip, error paths, 100,000-input fuzz).
