#!/usr/bin/env python3
"""Create build-manifest.json, SHA256SUMS.txt and XENON-BRIDGE.zip from a built XEX plus logs.

Refuses to run (non-zero exit) when the XEX is missing, so CI cannot report a release
that has no plugin in it. Never packages SDK binaries: only the files named on the command line.
"""
import argparse, hashlib, json, os, subprocess, sys, zipfile, datetime


def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--xex", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--extra", nargs="*", default=[], help="logs/docs to include")
    ap.add_argument("--toolchain", default="unspecified")
    ap.add_argument("--hardware-verified", action="store_true", help="never set by CI")
    a = ap.parse_args()

    if not os.path.isfile(a.xex):
        print(f"ERROR: XEX not found: {a.xex}", file=sys.stderr)
        return 1
    os.makedirs(a.out, exist_ok=True)
    files = [a.xex] + [f for f in a.extra if os.path.isfile(f)]
    missing = [f for f in a.extra if not os.path.isfile(f)]
    if missing:
        print(f"ERROR: missing extra files: {missing}", file=sys.stderr)
        return 1
    try:
        commit = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    except Exception:
        commit = "unknown"

    names = [os.path.basename(f) for f in files]
    if len(set(names)) != len(names):
        print(f"ERROR: duplicate file names in package: {names}", file=sys.stderr)
        return 1
    sums = {os.path.basename(f): sha256(f) for f in files}
    manifest = {
        "project": "XENON-BRIDGE",
        "commit": commit,
        "built_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"),
        "toolchain": a.toolchain,
        "artifacts": [{"name": os.path.basename(f), "bytes": os.path.getsize(f), "sha256": sums[os.path.basename(f)]} for f in files],
        "verification": {"build": "produced", "hardware_verified": bool(a.hardware_verified),
                         "note": "A built XEX is not proof of DashLaunch plugin compatibility."},
    }
    with open(os.path.join(a.out, "build-manifest.json"), "w") as f:
        json.dump(manifest, f, indent=2)
    with open(os.path.join(a.out, "SHA256SUMS.txt"), "w") as f:
        for name, digest in sums.items():
            f.write(f"{digest}  {name}\n")
    with zipfile.ZipFile(os.path.join(a.out, "XENON-BRIDGE.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        for f in files:
            z.write(f, os.path.basename(f))
        z.write(os.path.join(a.out, "build-manifest.json"), "build-manifest.json")
        z.write(os.path.join(a.out, "SHA256SUMS.txt"), "SHA256SUMS.txt")
    print(f"packaged {len(files)} file(s) into {a.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
