# XEX production path (local integration kit)

This kit now contains a minimal CMake system-plugin probe and a build entry point:

- `xex_probe/plugin_probe.c`: logs two lines from `plugin_main`, then returns/unloads.
- `xex_probe/CMakeLists.txt`: uses `xsdk_add_plugin(...)` and the SDK's `elf2xex.py --dll` path.
- `tools/build_xex_probe.sh`: checks the SDK/toolchain, builds `libxsdk_plugin.a`, builds the probe, then checks the `XEX2` signature.

## Build

Use a Linux host or Debian under WSL 2 with CMake 3.25+, Ninja, Make, Python 3, and enough free disk space. Obtain a local checkout of `xenosworks/xsdk`, then run:

```sh
export XSDK_ROOT="$HOME/xsdk"
export XSDK_TOOLCHAIN="$HOME/xsdk-gcc"
PLUGIN_BASE=0x91429000 ./tools/build_xex_probe.sh --bootstrap
```

`--bootstrap` runs xsdk's toolchain builder. It downloads GNU binutils, GCC and newlib source archives and verifies their SHA-256 values before building. After the toolchain exists, subsequent builds can omit `--bootstrap`.

`PLUGIN_BASE` is deliberately required. The helper checks 32-bit hexadecimal syntax, 4 KiB alignment, and the documented plugin range `0x90000000-0x9FFFFFFF`. `0x91429000` is one address mentioned in xsdk's kernel-17559 notes, but it may conflict with a plugin already installed on the actual console. Check the loaded-module map and choose an unused address before building a module intended to be loaded. Never load two modules at the same base.

## Scope and validation boundary

A successful build creates a real XEX2 system-DLL probe, not the completed XENON-BRIDGE driver. The probe does not enumerate USB, initialize RNDIS, move Ethernet frames, attach to XNet, or provide internet access. It writes to `\\Device\\Harddisk0\\Partition1\\xenon_bridge_probe.log`; the partition must be writable.

The xsdk repository documents its plugin interface as not yet fully verified on-console in its USB-Ethernet milestone. Therefore, a successful packer check proves only that a plausible XEX2 container was emitted. It does not prove the Xbox kernel will load the module or that it will remain stable across title changes.

## Protocol parser layer

`src/core/xb_wire.h` adds bounded parsers for Ethernet/VLAN, IPv4, UDP, USB descriptors/endpoints, RNDIS packet/query-complete messages, DHCP options, and DNS compressed names. See `docs/PROTOCOL-AUDIT-REV3.md` for validation and explicit limitations. These parsers do not submit USB transfers, execute RNDIS control transactions, or attach an interface to XNet.

## Packet data-path optimization

`src/core/xb_packet_queue.h` adds a fixed-storage SPSC queue (32 slots × 1536 bytes, about 48 KiB per queue), using acquire/release atomics, no heap allocation, a drop-newest policy on full queues, and zero-copy reserve/commit + peek/release APIs. The zero-copy API can avoid the queue layer's extra copies when the USB and network layers can consume the slot buffer directly. It is transport-neutral and not wired into USB/RNDIS/XNet. Keep one producer and one consumer; do not call `push` from multiple threads or `pop` from multiple threads.

The queue is intentionally bounded to avoid unbounded latency and memory growth. Capacity and drop policy should be tuned only after measuring packet bursts and throughput on the target console.
