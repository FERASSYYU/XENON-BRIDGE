#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BUILD="$ROOT/build/local-tests"
mkdir -p "$BUILD"
CC=${CC:-cc}
COMMON='-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror'

$CC $COMMON "$ROOT/tests/test_rate.c" -o "$BUILD/test_rate"
$CC $COMMON "$ROOT/tests/test_packet_queue.c" -o "$BUILD/test_packet_queue"
$CC $COMMON "$ROOT/tests/test_wire.c" -o "$BUILD/test_wire"
$CC $COMMON -pthread "$ROOT/tests/test_packet_queue_concurrent.c" -o "$BUILD/test_packet_queue_concurrent"
"$BUILD/test_rate"
"$BUILD/test_packet_queue"
"$BUILD/test_wire"
"$BUILD/test_packet_queue_concurrent"

if command -v clang >/dev/null 2>&1; then
  clang $COMMON "$ROOT/tests/test_rate.c" -o "$BUILD/test_rate_clang"
  clang $COMMON "$ROOT/tests/test_packet_queue.c" -o "$BUILD/test_packet_queue_clang"
  clang $COMMON "$ROOT/tests/test_wire.c" -o "$BUILD/test_wire_clang"
  clang $COMMON -pthread "$ROOT/tests/test_packet_queue_concurrent.c" -o "$BUILD/test_packet_queue_concurrent_clang"
  "$BUILD/test_rate_clang"
  "$BUILD/test_packet_queue_clang"
  "$BUILD/test_wire_clang"
  "$BUILD/test_packet_queue_concurrent_clang"
fi

if $CC $COMMON -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$ROOT/tests/test_rate.c" -o "$BUILD/test_rate_san" 2>/dev/null; then
  "$BUILD/test_rate_san"
fi
if $CC $COMMON -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$ROOT/tests/test_packet_queue.c" -o "$BUILD/test_packet_queue_san" 2>/dev/null; then
  "$BUILD/test_packet_queue_san"
fi
if $CC $COMMON -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$ROOT/tests/test_wire.c" -o "$BUILD/test_wire_san" 2>/dev/null; then
  "$BUILD/test_wire_san"
fi
