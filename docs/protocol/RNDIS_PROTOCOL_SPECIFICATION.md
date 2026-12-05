# RNDIS protocol notes (what `src/core/xb_rndis.c` implements)

All integers are little-endian on the wire. The Xbox 360 CPU is big-endian, so the core reads and writes bytes explicitly (`xb_get_le32`, `xb_put_le32`) and never casts a buffer to a struct.

## Evidence

| Item | Source | Level |
|---|---|---|
| Message type and status constants, OIDs, packet-filter bits, version 1.0 | Linux `include/linux/rndis.h`, read via [android.googlesource.com kernel/common be068f2903](https://android.googlesource.com/kernel/common/+/be068f2903/include/linux/rndis.h) | 2 |
| Message layouts (init, init_c, query, query_c, set, set_c, keepalive, keepalive_c, reset, reset_c, data header) | Linux `include/linux/usb/rndis_host.h`, read via [kernel/common 35556bed836f](https://android.googlesource.com/kernel/common/+/35556bed836f/include/linux/usb/rndis_host.h) | 2 |
| Control offsets counted from the `request_id` field (byte 8) | Consistent with the data header comment `data_offset; /* 36 -- right after header */` (44-byte header minus 8). For query/set/query_c it follows the same convention, which I have **not** confirmed from `rndis_host.c`. | 1 |
| Control transport (`SEND_ENCAPSULATED_COMMAND` 0x00 / `GET_ENCAPSULATED_RESPONSE` 0x01, interrupt RESPONSE_AVAILABLE) | Recalled from the CDC/RNDIS specifications. Not re-verified this session. Not implemented. | 0-1 |

Microsoft's RNDIS documentation and AOSP gadget sources have not been read yet.

## Messages implemented

| Message | Type | Length | Notes |
|---|---|---|---|
| INITIALIZE | 0x00000002 | 24 | major 1, minor 0, max transfer size |
| INITIALIZE_C | 0x80000002 | >= 52 | status, versions, flags, medium, max packets per message, max transfer size, packet alignment (parsed only) |
| QUERY / SET | 0x4 / 0x5 | 28 + payload | offset field = 20 |
| QUERY_C / SET_C | 0x80000004 / 0x80000005 | >= 24 / >= 16 | payload ignored when status is not success |
| KEEPALIVE / KEEPALIVE_C | 0x8 / 0x80000008 | 12 / 16 | device-originated keepalives are answerable with `xb_rndis_build_keepalive_c` |
| RESET / RESET_C | 0x6 / 0x80000006 | 12 / 16 | no request id |
| HALT | 0x3 | 12 | |
| INDICATE_STATUS | 0x7 | >= 12 | status only (media connect/disconnect) |
| PACKET | 0x1 | 44 + frame | `data_offset` 36; OOB and per-packet info regions are bounds-checked and ignored |

## Input validation rules (untrusted device)

- `msg_len` must be >= 8, >= the fixed size of that message, and <= bytes actually received.
- Every offset/length pair is computed in 64-bit and must stay inside `[end of fixed header, msg_len]`; data may not overlap the header.
- Frame length must be in `[14, max_frame]`.
- A bad packet aborts the transfer and sets the cursor to the end, so a malformed stream cannot loop.
- Completions must match the pending request type and id (`xb_req_tracker`); id 0 is never issued; time comparison is wrap-safe.

## Open items (not implemented, not verified)

- Control transport over USB (needs the Xbox USB API: control transfers via `UsbdQueueAsyncTransfer` on the default endpoint, per NetUsb360 `Usbd.h`).
- RNDIS data alignment (`packet_alignment`), zero-length-packet handling, `max_packets_per_message` batching on TX.
- Which OIDs the target phone needs beyond MAC, link status, filter. Android-specific behaviour: BLOCKED without a descriptor capture from the target phone.

State machine: see [RNDIS_STATE_MACHINE.md](RNDIS_STATE_MACHINE.md).
