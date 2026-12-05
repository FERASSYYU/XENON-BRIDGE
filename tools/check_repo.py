#!/usr/bin/env python3
"""Repository validation (Workflow A): structure, required files, doc links, simple secret scan."""
import os, re, subprocess, sys

REQUIRED = ["README.md", "PROJECT_STATUS.md", "KNOWN_LIMITATIONS.md", "NEXT_STEPS.md", "CHANGELOG.md", "Makefile",
            "src/core/xb_rndis.c", "src/core/xb_rndis.h", "src/core/xb_usbdesc.c", "src/core/xb_sm.c",
            "tests/host/test_main.c", ".github/workflows/ci.yml"]
SECRET = re.compile(r"(AKIA[0-9A-Z]{16}|-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----|ghp_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{30,}|xox[baprs]-[A-Za-z0-9-]{10,})")
BINARY_EXT = {".lib", ".dll", ".pdb", ".exe", ".obj"}  # SDK binaries must never be committed
errors = []

for f in REQUIRED:
    if not os.path.isfile(f):
        errors.append(f"missing required file: {f}")

files = subprocess.check_output(["git", "ls-files"], text=True).splitlines()
for f in files:
    if os.path.splitext(f)[1].lower() in BINARY_EXT:
        errors.append(f"SDK-type binary committed: {f}")
    if not os.path.isfile(f) or os.path.getsize(f) > 2_000_000:
        continue
    try:
        text = open(f, encoding="utf-8").read()
    except UnicodeDecodeError:
        continue
    if SECRET.search(text):
        errors.append(f"possible secret in {f}")
    if f.endswith(".md"):
        for m in re.finditer(r"\]\(([^)#\s]+)(#[^)]*)?\)", text):
            target = m.group(1)
            if re.match(r"[a-z]+:", target):
                continue
            p = os.path.normpath(os.path.join(os.path.dirname(f), target))
            if not os.path.exists(p):
                errors.append(f"{f}: broken link -> {target}")
    if f.endswith(".md") and not text.strip():
        errors.append(f"empty documentation file: {f}")

if os.path.exists(".gitmodules"):
    for line in open(".gitmodules"):
        if line.strip().startswith("path"):
            p = line.split("=", 1)[1].strip()
            if not os.path.isdir(p) or not os.listdir(p):
                errors.append(f"submodule not checked out: {p}")

for e in errors:
    print("ERROR:", e, file=sys.stderr)
print("repository validation:", "FAIL" if errors else "OK")
sys.exit(1 if errors else 0)
