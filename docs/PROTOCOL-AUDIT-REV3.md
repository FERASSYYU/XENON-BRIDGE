# Protocol parser and robustness audit — REV3

## Implemented bounded parsers

`src/core/xb_wire.h` contains allocation-free parsers that operate only on caller-provided byte spans:

- Ethernet II with up to two stacked 802.1Q/802.1ad VLAN tags; rejects 802.3 length-field frames as unsupported.
- IPv4: version, IHL, total length, reserved fragment flag, optional header checksum, source/destination, protocol, and fragmentation metadata.
- UDP: minimum header, datagram length, ports, and bounded payload view.
- USB descriptor iteration and standard endpoint descriptors, including little-endian `wMaxPacketSize`, reserved bits, endpoint zero, and truncation checks.
- RNDIS `REMOTE_NDIS_PACKET_MSG` with the DataOffset base correctly treated as the DataOffset field at byte 8; validates the entire message and data span before returning a view.
- RNDIS `QUERY_CMPLT` with InformationBufferOffset relative to its field at byte 20.
- DHCP option traversal with magic-cookie, PAD, END, and length-boundary handling.
- DNS name skipping with bounded compression-pointer hops, prior-pointer validation, label limits, and expanded-name length limits.

All returned payloads are borrowed views into the original input. The caller must retain the source buffer while using them.

## Bugs found and fixed in the existing overlay

1. `xb_packet_queue_count()` loaded `head` before `tail`. If the consumer advanced `tail` between those reads, unsigned subtraction could underflow and report a false full queue. It now snapshots `tail` first and clamps the approximate concurrent count.
2. `dropped_packets` previously wrapped after 2^32 drops. It now saturates at `UINT32_MAX` using an atomic compare/exchange loop.
3. The XEX build helper previously documented 4 KiB alignment but did not enforce it. It now validates hexadecimal syntax, 32-bit width, 4 KiB alignment, and the documented plugin address range before proceeding.
4. USB endpoint `wMaxPacketSize` is little-endian, not big-endian. The parser reads it correctly and validates the descriptor's declared length against the available span.
5. RNDIS packet data bounds now reject offsets that would underflow the remaining-length calculation, and zero-length packet data is rejected.
6. DNS compression pointers must reference an earlier location; forward/self references are rejected, with a bounded hop count retained as a second guard.

## Validation performed

`tools/run_local_tests.sh` runs:

- rate helper: 6 test groups;
- packet queue: 6 test groups, including wraparound, full queue, saturation, reservation lifecycle, and boundary checks;
- wire parsers: 8 test groups, including 20,000 deterministic malformed-input rounds;
- concurrent SPSC producer/consumer stress test.

Observed successful runs with GCC and Clang, AddressSanitizer + UndefinedBehaviorSanitizer on queue and wire tests, GCC `-fanalyzer` on wire tests, and GCC ThreadSanitizer on the concurrent queue test. Shell syntax checks pass. The concurrent stress test's delivered/dropped split varies by scheduler and is not a throughput benchmark.

## Explicit non-implementation boundary

These are protocol parsers, not a complete protocol stack or driver. They do not:

- enumerate or claim a USB device through the Xbox 360 kernel USB stack;
- submit USB control/bulk transfers or handle asynchronous completion/DPC lifetime;
- issue RNDIS INITIALIZE, QUERY, SET, KEEPALIVE, RESET, or HALT transactions;
- implement RNDIS OID policy, packet filtering, multicast, or link-state management;
- perform IPv4 reassembly, ARP, ICMP, DHCP client state machine, DNS transaction handling, routing, or NAT;
- attach an interface to XNet or change the console's route selection.

Those operations require the Xbox-specific kernel interfaces and hardware validation. Parser tests cannot establish USB compatibility or Internet connectivity.
