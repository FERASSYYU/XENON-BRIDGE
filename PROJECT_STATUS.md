# XENON-BRIDGE project status

Updated 2026-12-05 on branch `feature/host-core-and-ci`.

**Overall progress: 21/88 task weight = 23%.** A task counts only when it reaches its own target evidence level; partial work earns 0. Hardware tasks are weighted heavily on purpose and stay visible.

## Evidence levels
0 not investigated, 1 researched, 2 source verified, 3 implemented, 4 software tested, 5 build verified, 6 hardware verified.

## What genuinely works
- Host-side RNDIS core (Level 4): message builders/parsers, packet framing, request tracker, state machine, descriptor parser, diagnostics counters. 171 checks pass, also under ASan/UBSan.
- Nothing runs on an Xbox. No plugin has been built. No hardware test has been run.

## Phase progress

| Phase | Done weight | Total weight |
|---|---|---|
| 0 Baseline | 1 | 1 |
| 1 Dependencies | 0 | 10 |
| 2 USB host | 0 | 5 |
| 3 RNDIS | 10 | 17 |
| 4 Android | 0 | 3 |
| 5 Network | 0 | 5 |
| 6 Architecture | 0 | 3 |
| 7 Implementation | 1 | 9 |
| 8 Guide UI | 0 | 3 |
| 9 Build | 0 | 9 |
| 10 CI | 4 | 4 |
| 11 Testing | 4 | 6 |
| 14 Hardware | 1 | 13 |

## Task ledger

| ID | Task | Weight | Target | Now | Status | Evidence |
|---|---|---|---|---|---|---|
| 0.1 | Repository inspection | 1 | L2 | L2 | done | docs/research/REPOSITORY_BASELINE.md |
| 1.1 | Verify canonical repos (5) | 2 | L2 | L1 | partial: 3 of 5 verified; Free60Project/xkelib and xeghosted/xex-wine-build unreachable | docs/research/DEPENDENCY_AUDIT.md |
| 1.2 | NetUsb360 source audit | 3 | L2 | L1 | partial: entry, USB, NIC hooks read; threading/memory/reconnect not audited | docs/research/NETUSB360_SOURCE_AUDIT.md |
| 1.3 | CUsbEnet audit and comparison | 2 | L2 | L0 | not started (same tree layout noted only) |  |
| 1.4 | xkelib API map | 3 | L2 | L0 | not started (Usbd/Nic ordinals seen in NetUsb360 and kernelExpEnum.h only) |  |
| 2.x | USB host/kernel API catalog, lifecycle, Trinity | 5 | L2 | L1 | partial: Usbd* ordinals and signatures recorded from NetUsb360 Usbd.h; not cross-verified | docs/research/NETUSB360_SOURCE_AUDIT.md |
| 3.1 | Descriptor parser | 2 | L4 | L4 | done (host) | src/core/xb_usbdesc.c |
| 3.2 | Control message builders/parsers + request tracking | 3 | L4 | L4 | done (host); USB transport not implemented | src/core/xb_rndis.c |
| 3.3 | Packet engine (parse/build/validate) | 3 | L4 | L4 | done (host) | src/core/xb_rndis.c |
| 3.4 | OID support (constants only) | 2 | L4 | L2 | partial: 9 OIDs defined and verified from Linux; no per-device need analysis | docs/protocol/RNDIS_PROTOCOL_SPECIFICATION.md |
| 3.5 | Notifications/polling transport | 2 | L4 | L1 | not implemented; encapsulated-command requests unverified |  |
| 3.6 | State machine | 2 | L4 | L4 | done (host) | src/core/xb_sm.c |
| 3.7 | Recovery on real USB events | 3 | L6 | L0 | BLOCKED: needs verified Xbox USB behaviour + hardware |  |
| 4.x | Android gadget/tethering research and capture procedure | 3 | L2 | L0 | not started; target-phone descriptors BLOCKED |  |
| 5.x | XNet/NIC integration, DHCP/DNS, packet path | 5 | L2 | L1 | partial: Nic* detour surface found in NetUsb360; nothing else | docs/research/NETUSB360_SOURCE_AUDIT.md |
| 6.x | Architecture docs | 3 | L2 | L0 | not started |  |
| 7.a | Diagnostics model + error classification | 1 | L4 | L4 | done (host) | src/core/xb_diag.c |
| 7.b | Xbox USB transport, NIC integration, plugin lifecycle | 8 | L6 | L0 | not started; needs verified APIs and toolchain |  |
| 8.x | Guide UI research/feasibility | 3 | L2 | L0 | not started |  |
| 9.1 | Toolchain analysis | 3 | L2 | L1 | partial: options compared from source; no build attempted | docs/build/TOOLCHAIN_ANALYSIS.md |
| 9.3 | Xbox plugin build proof | 6 | L5 | L0 | BLOCKED: no toolchain here |  |
| 10.x | Workflows A, B, C, E, F written; D gated | 4 | L4 | L4 | host jobs green on GitHub (run 47522895928); xbox-build never executed | docs/build/CI_PIPELINE.md |
| 11.x | Unit + malformed + fuzz-lite tests | 4 | L4 | L4 | done (171 checks pass, plain and ASan/UBSan) | docs/testing/HOST_TEST_RESULTS.md |
| 11.i | Integration tests with mock transport | 2 | L4 | L0 | not started |  |
| 14.x | Trinity hardware test plan written | 1 | L2 | L2 | done (plan only; all tests NOT RUN) | docs/testing/TRINITY_HARDWARE_TEST_PLAN.md |
| 14.h | Hardware verification (20 tests) | 12 | L6 | L0 | BLOCKED: no hardware |  |

Phases 12 (performance) and 13 (security review) are not started and carry no weight yet; the input-validation rules already implemented are listed in `docs/protocol/RNDIS_PROTOCOL_SPECIFICATION.md`.

## Source files changed
`src/core/*`, `tests/host/test_main.c`, `fuzz/*`, `Makefile`, `tools/*`, `.github/workflows/ci.yml`, `docs/**`, root `*.md`.

## Blocked
- Xbox build: no XDK, no xsdk toolchain, no hardware in this environment.
- Target-phone descriptors and RNDIS behaviour: no phone capture.
- Hardware tests 1-20.
- `Free60Project/xkelib` and `xeghosted/xex-wine-build`: need correct URLs or access.

See also [KNOWN_LIMITATIONS.md](KNOWN_LIMITATIONS.md) and [NEXT_STEPS.md](NEXT_STEPS.md).
