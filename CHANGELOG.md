# Changelog

## Unreleased (branch `feature/host-core-and-ci`)
- Added portable core: RNDIS builders/parsers, request tracker, USB descriptor parser, state machine, diagnostics.
- Added host tests (171 checks), libFuzzer targets, Makefile.
- Added CI workflow and tools (`check_repo.py`, `verify_xex.py`, `package_release.py`).
- Added research, protocol, build and testing documentation and `PROJECT_STATUS.md`.
- Fixed: a corrupt head slot in the packet queue blocked the consumer forever; `peek_read` now discards it (regression test `packet_queue_skips_corrupt_slot`).
- Fixed: `xex-build.yml` no longer swallows a failed toolchain bootstrap.
- Hardened: `package_release.py` refuses duplicate file names; `verify_xex.py` refuses files over 64 MiB.
