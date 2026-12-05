#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
XSDK_ROOT="${XSDK_ROOT:-$HOME/xsdk}"
XSDK_TOOLCHAIN="${XSDK_TOOLCHAIN:-$HOME/xsdk-gcc}"
BUILD_DIR="${BUILD_DIR:-$HERE/build/xex-probe}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)}"
PLUGIN_BASE="${PLUGIN_BASE:-}"
BOOTSTRAP=0

usage() {
  cat <<USAGE
Usage: $0 [--bootstrap]

Builds a minimal Xbox 360 system-plugin XEX2 smoke test using xenosworks/xsdk.

Environment:
  XSDK_ROOT       xsdk checkout (default: ~/xsdk)
  XSDK_TOOLCHAIN  xsdk GCC install prefix (default: ~/xsdk-gcc)
  BUILD_DIR       output/build directory
  JOBS            parallel jobs
  PLUGIN_BASE     REQUIRED: unused, 4 KiB-aligned plugin image base

--bootstrap  Build the xsdk GCC/binutils/newlib toolchain if it is absent.
             This downloads upstream GNU source archives and needs network + disk space.
USAGE
}

for arg in "$@"; do
  case "$arg" in
    --bootstrap) BOOTSTRAP=1 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown argument: $arg" >&2; usage >&2; exit 2 ;;
  esac
done

fail() { echo "build_xex_probe: $*" >&2; exit 1; }

[[ -n "$PLUGIN_BASE" ]] || fail "set PLUGIN_BASE to a free 4 KiB-aligned address; never reuse another module's base"
[[ "$PLUGIN_BASE" =~ ^0x[0-9A-Fa-f]{1,8}$ ]] || fail "PLUGIN_BASE must be a 32-bit hexadecimal address such as 0x91429000"
PLUGIN_BASE_VALUE=$((PLUGIN_BASE))
(( (PLUGIN_BASE_VALUE & 0xFFF) == 0 )) || fail "PLUGIN_BASE must be aligned to 4 KiB"
(( PLUGIN_BASE_VALUE >= 0x90000000 && PLUGIN_BASE_VALUE <= 0x9FFFF000 )) || fail "PLUGIN_BASE must be in the documented 0x90000000-0x9FFFFFFF plugin range"
[[ -d "$XSDK_ROOT" ]] || fail "xsdk checkout not found: $XSDK_ROOT (set XSDK_ROOT to a local checkout)"
for f in tools/toolchain/build.sh Makefile cmake/xsdk.cmake src/xsdk_plugin.ld include/xsdk/plugin.h tools/elf2xex.py tools/check_plugin.py; do
  [[ -f "$XSDK_ROOT/$f" ]] || fail "xsdk checkout is missing required file: $f"
done

for tool in cmake ninja make python3; do
  command -v "$tool" >/dev/null 2>&1 || fail "required host tool not found: $tool"
done

COMPILER="$XSDK_TOOLCHAIN/bin/powerpc-xsdk-elf-gcc"
if [[ ! -x "$COMPILER" ]]; then
  if [[ "$BOOTSTRAP" -ne 1 ]]; then
    fail "cross compiler missing: $COMPILER; rerun with --bootstrap (requires network and about 10 GB free during build)"
  fi
  echo "[1/4] Building pinned xsdk PowerPC toolchain..."
  PREFIX="$XSDK_TOOLCHAIN" WORK="${XSDK_TOOLCHAIN}-work" JOBS="$JOBS" \
    bash "$XSDK_ROOT/tools/toolchain/build.sh"
fi
[[ -x "$COMPILER" ]] || fail "toolchain bootstrap did not produce $COMPILER"

TOOLCHAIN_PREFIX="$XSDK_TOOLCHAIN/bin/powerpc-xsdk-elf-"
echo "[2/4] Building xsdk plugin runtime..."
# libxsdk.a is the link library CMake's compiler check and xsdk.cmake need; libxsdk_plugin.a is the plugin runtime.
make -C "$XSDK_ROOT" -j"$JOBS" "TOOLCHAIN=$TOOLCHAIN_PREFIX" build/libxsdk.a build/libxsdk_plugin.a
[[ -s "$XSDK_ROOT/build/libxsdk.a" ]] || fail "libxsdk.a was not produced"
[[ -s "$XSDK_ROOT/build/libxsdk_plugin.a" ]] || fail "libxsdk_plugin.a was not produced"

echo "[3/4] Compiling and packaging XEX2 probe..."
cmake -S "$HERE/xex_probe" -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$XSDK_ROOT/cmake/xsdk.cmake" \
  -DXSDK_TOOLCHAIN="$XSDK_TOOLCHAIN" \
  -DPLUGIN_BASE="$PLUGIN_BASE"
cmake --build "$BUILD_DIR" --target xenon_bridge_probe_xex

XEX="$BUILD_DIR/xenon_bridge_probe.xex"
[[ -s "$XEX" ]] || fail "expected XEX output not found: $XEX"
python3 - "$XEX" <<'PY'
import pathlib, sys
p = pathlib.Path(sys.argv[1])
data = p.read_bytes()
if len(data) < 0x100 or data[:4] != b"XEX2":
    raise SystemExit(f"XEX validation failed: {p} is not a plausible XEX2 container")
print(f"XEX2 container check: PASS ({len(data)} bytes): {p}")
PY

echo "[4/4] Build completed. This is only a plugin loader/logging probe."
echo "$XEX"
