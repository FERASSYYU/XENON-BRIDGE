XENON-BRIDGE local engineering overlay

What is included
----------------
1) src/core/xb_rate.h
   Monotonic RX/TX rate calculator. Rates are milli-Mbps (1000 = 1.000 Mbps).

2) src/core/xb_packet_queue.h
   Fixed-storage SPSC packet queue: 32 x 1536-byte slots (~48 KiB per direction),
   acquire/release synchronization, no heap allocation, bounded drop-newest policy,
   and zero-copy reserve/commit + peek/release APIs. Exactly one producer and one
   consumer are allowed. Count snapshot and saturating drop-counter bugs were fixed.

3) src/core/xb_wire.h
   Bounded Ethernet/VLAN, IPv4, UDP, USB descriptor/endpoint, RNDIS packet/query,
   DHCP-option and DNS-name parsers. These parse supplied buffers only; they do not
   perform USB I/O, RNDIS control exchanges, DHCP client operation or XNet routing.
   See docs/PROTOCOL-AUDIT-REV3.md.

4) xex_probe/ and tools/build_xex_probe.sh
   A minimal system-plugin XEX2 build probe using the public xenosworks/xsdk
   toolchain, plugin runtime and elf2xex packer. It logs two lines and returns;
   it is not the finished network bridge. See docs/XEX-BUILD-PATH.md.

5) tests/
   Standalone tests for rate calculation, queue boundaries/FIFO/index wrap,
   zero-copy reservations, concurrent SPSC operation, protocol boundaries and
   20,000 deterministic malformed-input rounds.

Local validation performed
--------------------------
- GCC 14.2 and Clang 17: rate (6 groups), queue (6 groups), wire parsers
  (8 groups plus 20,000 malformed-input rounds), and concurrent SPSC stress passed.
- GCC AddressSanitizer + UndefinedBehaviorSanitizer: queue and wire tests passed.
- GCC ThreadSanitizer: concurrent queue test passed without a reported race.
- GCC `-fanalyzer` on wire parsers and shell syntax checks passed.
- XEX helper rejected unaligned and out-of-range bases; accepted a valid-format
  base and then correctly stopped because the xsdk checkout is absent.

Important boundaries
-------------------
- No full checkout of FERASSYYU/XENON-BRIDGE is mounted locally, so this overlay
  has not been merged into the repository or committed to GitHub.
- No PowerPC-XSDK compiler/toolchain is installed in this environment, and
  outbound GitHub/DNS access is unavailable here. Therefore build_xex_probe.sh
  has NOT been able to run and no XEX was generated in this session.
- A successful XEX probe build would validate compilation/packaging only. It
  would not implement or validate USB enumeration, RNDIS, Ethernet transport,
  XNet attachment, DHCP, DNS, or Internet access.
- The upstream xsdk documentation itself marks its plugin path as not yet fully
  verified on-console. Do not load the probe on a console until the plugin base
  is checked against the actual loaded modules and the loader behavior is tested.

Apply the core headers by copying src/core/xb_rate.h, src/core/xb_packet_queue.h,
and src/core/xb_wire.h into the matching repository directory. The xex_probe
and build scripts are an isolated future build path and need the upstream xsdk
checkout/toolchain described in docs/XEX-BUILD-PATH.md.
