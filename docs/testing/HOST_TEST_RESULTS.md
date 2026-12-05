# Host test results

Generated from `make test` (gcc, `-std=c99 -Wall -Wextra -Wpedantic -Werror`) and `make sanitize` (ASan + UBSan, `-fno-sanitize-recover=all`) in this environment on 2026-12-05.
Per-check lines (name, expected, actual, PASS/FAIL, source path) are in `build/protocol_test_results.txt`, produced by CI as an artifact.

**Scope:** these tests exercise the portable core in `src/core/`. They do **not** show that the Xbox plugin builds or runs (evidence Level 4 for the core only).

| Test | Checks passed | Checks failed |
|---|---|---|
| `build_init_layout` | 11 | 0 |
| `build_query_and_set_layout` | 9 | 0 |
| `build_rejects_bad_args` | 5 | 0 |
| `build_keepalive_reset_halt` | 8 | 0 |
| `parse_init_complete` | 5 | 0 |
| `parse_init_truncated_and_wrong_type` | 4 | 0 |
| `parse_query_complete_mac` | 3 | 0 |
| `parse_query_complete_rejects_bad_offsets` | 5 | 0 |
| `parse_query_complete_device_error_ignores_payload` | 4 | 0 |
| `parse_set_keepalive_reset_indicate` | 9 | 0 |
| `packet_roundtrip_and_multi` | 10 | 0 |
| `packet_rejects_invalid` | 12 | 0 |
| `packet_trailing_garbage_is_error_not_loop` | 2 | 0 |
| `request_tracker_matching` | 9 | 0 |
| `request_tracker_reset_has_no_id` | 3 | 0 |
| `request_tracker_timeout_and_wraparound` | 5 | 0 |
| `request_id_never_zero_after_wrap` | 2 | 0 |
| `sm_happy_path` | 6 | 0 |
| `sm_illegal_transitions_rejected` | 9 | 0 |
| `sm_recovery_and_budget` | 10 | 0 |
| `sm_removal_and_shutdown` | 8 | 0 |
| `sm_fatal_error` | 4 | 0 |
| `sm_no_event_corrupts_state` | 1 | 0 |
| `usb_find_rndis_basic` | 8 | 0 |
| `usb_find_rndis_renumbered_interfaces` | 5 | 0 |
| `usb_find_rndis_not_found_and_malformed` | 5 | 0 |
| `usb_find_rndis_needs_bulk_pair` | 1 | 0 |
| `diag_counters` | 7 | 0 |
| `fuzz_lite_parsers_never_crash` | 1 | 0 |

**Total: 171 checks, 0 failed.** Plain and sanitizer runs both: 0 failures.

## Not run here

- libFuzzer targets (`make fuzz`): the clang libFuzzer runtime is missing from this environment, so they were not executed here. The `fuzz_lite_parsers_never_crash` test (200,000 deterministic mutations under ASan/UBSan) ran instead. CI runs the libFuzzer targets for 60 s each; no CI run has happened yet.
- cppcheck: not installed here; first run is in CI. `gcc -fanalyzer -Wconversion` on `src/core/*.c` was clean locally.
- Xbox build and all hardware tests: not run (see `PROJECT_STATUS.md`).
