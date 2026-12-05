# Test results (2026-12-05, this environment)

| Suite | Command | Result |
|---|---|---|
| Host protocol tests (branch) | `make test` | 171 checks, 0 failed |
| Host tests under ASan/UBSan | `make sanitize` | 171 checks, 0 failed (run earlier this session) |
| REV3 overlay (rate, queue, wire, concurrent SPSC incl. 20,000 malformed rounds) | `make rev3` / `tools/run_local_tests.sh` | All groups pass; exit 0 |
| Repository validation | `python3 tools/check_repo.py` | OK |
| xex_probe compile check against xsdk headers | host gcc `-fsyntax-only` | Pass |
| Clang | not rerun in this pass | CI runs it |

REV3 historical claims (GCC 14.2, Clang 17, TSan) were not re-verified here beyond the test script above, which passed with the local compiler.

## Not run
- XEX build, XEX verification, any hardware test, fuzzing in this pass (CI runs 60 s libFuzzer).
