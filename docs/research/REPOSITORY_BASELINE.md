# Repository baseline

Inspected 2026-12-05 before any change.

- Repository: [FERASSYYU/XENON-BRIDGE](https://github.com/FERASSYYU/XENON-BRIDGE), public, default branch `main`.
- Initial commit `11745748c73ce010e65595598fb1833d0239ae04`; contents: `README.md` with one line (`# XENON-BRIDGE`).
- No source files, build files, workflows, submodules, tests, TODOs or documentation existed.
- Therefore there was no existing code to audit for plugin entry point, kernel imports, USB or network functions, logging, threading, memory or CI. Technical debt at baseline: none (empty).

Work is on branch `feature/host-core-and-ci`; `main` is untouched.

Layout added by this branch:

| Path | Content |
|---|---|
| `src/core/` | Portable C99 core: RNDIS builders/parsers, USB descriptor parser, state machine, diagnostics. No Xbox dependencies. |
| `tests/host/` | Host test program. |
| `fuzz/` | libFuzzer targets. |
| `tools/` | `check_repo.py`, `verify_xex.py`, `package_release.py`. |
| `.github/workflows/ci.yml` | CI. |
| `docs/` | Research, protocol, build, testing. |
