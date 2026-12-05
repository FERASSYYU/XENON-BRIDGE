# Test strategy

| Layer | What | Where | Status |
|---|---|---|---|
| Unit | RNDIS serialization/parsing, request tracking, state machine, USB descriptor parsing, diagnostics counters | `tests/host/test_main.c` | Implemented, 171 checks pass (`HOST_TEST_RESULTS.md`) |
| Malformed input | truncated messages, bad types, zero/huge lengths, offsets overlapping headers, 32-bit overflow of offset+length, trailing garbage, zero-length descriptors | same file (`packet_rejects_invalid`, `parse_query_complete_rejects_bad_offsets`, `usb_find_rndis_not_found_and_malformed`) | Implemented |
| Mutation fuzz-lite | 200,000 deterministic mutations of valid messages and descriptors under ASan/UBSan; returned frames must lie inside the input | `fuzz_lite_parsers_never_crash` | Implemented |
| libFuzzer | `fuzz/fuzz_rndis.c`, `fuzz/fuzz_usbdesc.c` | CI `fuzz` job | Written; not run (runtime missing locally, no CI run yet) |
| Integration | control-request sequences, packet-transfer, removal and recovery simulation | none | **Not started**: needs a mock USB transport layer |
| Regression | one test per discovered bug | none yet | Policy: every future bug gets one |
| Hardware | `TRINITY_HARDWARE_TEST_PLAN.md` | n/a | **NOT RUN** |

Real-device descriptor data: the descriptor tests use a synthetic configuration built from the public descriptor structure, **not** a capture from a real phone. Target-phone validation is BLOCKED.
