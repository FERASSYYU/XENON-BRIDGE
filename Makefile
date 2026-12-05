# Host-side build and tests for XENON-BRIDGE core. The Xbox plugin build is separate (see docs/build).
CC     ?= gcc
CFLAGS ?= -std=c99 -O1 -g -Wall -Wextra -Wpedantic -Werror
SRC     = $(wildcard src/core/*.c)
BUILD   = build

all: test

$(BUILD)/test_host: $(SRC) tests/host/test_main.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SRC) tests/host/test_main.c -o $@

$(BUILD)/test_host_san: $(SRC) tests/host/test_main.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-sanitize-recover=all $(SRC) tests/host/test_main.c -o $@

test: $(BUILD)/test_host
	$(BUILD)/test_host | tee $(BUILD)/protocol_test_results.txt; test $${PIPESTATUS[0]} -eq 0

sanitize: $(BUILD)/test_host_san
	$(BUILD)/test_host_san | tee $(BUILD)/protocol_test_results_san.txt; test $${PIPESTATUS[0]} -eq 0

clean:
	rm -rf $(BUILD)

.PHONY: all test sanitize clean

# libFuzzer targets (clang only). FUZZ_TIME is seconds per target.
FUZZ_TIME ?= 20
fuzz:
	@mkdir -p $(BUILD)
	clang -g -O1 -fsanitize=fuzzer,address,undefined $(filter-out src/core/xb_sm.c src/core/xb_diag.c,$(SRC)) fuzz/fuzz_rndis.c -o $(BUILD)/fuzz_rndis
	clang -g -O1 -fsanitize=fuzzer,address,undefined src/core/xb_usbdesc.c fuzz/fuzz_usbdesc.c -o $(BUILD)/fuzz_usbdesc
	$(BUILD)/fuzz_rndis -max_total_time=$(FUZZ_TIME)
	$(BUILD)/fuzz_usbdesc -max_total_time=$(FUZZ_TIME)

.PHONY: fuzz

# REV3 overlay tests (rate, packet queue, wire parsers, concurrent SPSC) via the local test script.
rev3:
	sh tools/run_local_tests.sh

.PHONY: rev3
