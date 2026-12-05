#!/usr/bin/env python3
"""Structural check of an Xbox 360 XEX2 file. Exit 0 only if every check passes.

This verifies file structure ONLY. It does not prove the module loads on a console,
nor that DashLaunch accepts it as a plugin (only hardware testing proves that).

XEX2 header (big-endian): magic 'XEX2', module_flags, pe_data_offset, reserved,
security_info_offset, optional_header_count (xenia:src/xenia/kernel/util/xex2_info.h).
Module flag values follow xsdk tools/elf2xex.py: TITLE=0x1, SYSTEM_DLL=0x0A.
"""
import argparse, json, os, struct, sys

MODULE_TITLE = 0x1
MODULE_DLL = 0x8


def verify(path, expect_plugin, min_size=0x1000):
    errors, info = [], {}
    MAX_BYTES = 64 * 1024 * 1024
    try:
        if os.path.getsize(path) > MAX_BYTES:
            return [f"file larger than {MAX_BYTES} bytes; not a plausible plugin XEX"], {}
        data = open(path, "rb").read()
    except OSError as e:
        return [f"cannot read {path}: {e}"], info
    info["size"] = len(data)
    if len(data) < min_size:
        errors.append(f"file too small: {len(data)} bytes")
    if len(data) < 24:
        return errors + ["shorter than the 24-byte XEX2 header"], info
    magic, flags, pe_off, _res, sec_off, opt_count = struct.unpack(">4sIIIII", data[:24])
    info.update(module_flags=hex(flags), pe_data_offset=pe_off, security_info_offset=sec_off,
                optional_header_count=opt_count)
    if magic != b"XEX2":
        errors.append(f"bad magic {magic!r}, expected b'XEX2'")
    if not (24 <= pe_off < len(data)):
        errors.append(f"pe_data_offset {pe_off:#x} outside the file")
    if not (24 <= sec_off < len(data)):
        errors.append(f"security_info_offset {sec_off:#x} outside the file")
    if opt_count > 0xFF or 24 + opt_count * 8 > len(data):
        errors.append(f"optional header table ({opt_count} entries) does not fit the file")
    if expect_plugin:
        if not flags & MODULE_DLL:
            errors.append("module flags lack the DLL bit; this is not a plugin/system-DLL module")
        if flags & MODULE_TITLE:
            errors.append("module is flagged as a title; a plugin must not be")
    return errors, info


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("xex")
    ap.add_argument("--plugin", action="store_true", help="require plugin (system DLL) module flags")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args()
    errors, info = verify(a.xex, a.plugin)
    if a.json:
        print(json.dumps({"file": a.xex, "info": info, "errors": errors}, indent=2))
    else:
        for k, v in info.items():
            print(f"{k}: {v}")
        for e in errors:
            print(f"ERROR: {e}", file=sys.stderr)
        print("XEX structure: " + ("FAIL" if errors else "OK (structure only; not a compatibility claim)"))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
