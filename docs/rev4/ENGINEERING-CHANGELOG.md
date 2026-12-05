# Engineering changelog (REV4 pass)

- Integrated REV3 overlay into `feature/host-core-and-ci`: `src/core/xb_rate.h`, `xb_packet_queue.h`, `xb_wire.h`; tests `tests/test_*.c`; `tools/run_local_tests.sh`, `tools/build_xex_probe.sh`; `xex_probe/`; docs `docs/PROTOCOL-AUDIT-REV3.md`, `docs/XEX-BUILD-PATH.md`, `docs/REV3-README-APPLY.txt`. No REV3 file was altered.
- Added `make rev3` and a CI step running the REV3 tests in `host-tests`.
- Verified `xex_probe/plugin_probe.c` compiles against xsdk's public headers.
- Added REV4 status documents under `docs/rev4/`.
- Not changed: RNDIS core, state machine, descriptor parser, and their tests.
- Nothing pushed; `main` untouched.
