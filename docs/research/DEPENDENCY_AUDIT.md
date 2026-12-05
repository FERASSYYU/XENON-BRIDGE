# Dependency audit

Audit date: 2026-12-05. Method: shallow clones of each repository, inspection of README, LICENSE, `.gitmodules` and source. Nothing was built (no XDK here).

| Dependency | Purpose | License | Exact commit audited | Reuse decision | Reason |
|---|---|---|---|---|---|
| [marcusisdahl/NetUsb360](https://github.com/marcusisdahl/NetUsb360) (`main`) | USB-Ethernet plugin for retail 17559; the closest existing reference | GPL-2.0-only (its README; LICENSE is GPLv2 text) | `d87647dcb5be5ab6fb9dd9c6854d7b496381364d` (2026-11-30) | **Reference only. No code copied.** | GPL-2.0-only would bind XENON-BRIDGE; its README says the driver is a "port of the USB Ethernet driver Microsoft shipped in early Xbox 360 development recoveries". That is a provenance risk against the "no proprietary Microsoft material" rule. See below. |
| [proferabg/CUsbEnet](https://github.com/proferabg/CUsbEnet) (`main`) | Upstream of NetUsb360 | GPL-2.0 (LICENSE is GPLv2 text) | `6b29507d1808d6e5a1716c85a94aa52ae84df8de` (2026-09-03) | Reference only | Same code lineage and the same concerns. Its tree matches NetUsb360's file layout. |
| `Free60Project/xkelib` (URL as given) | Kernel/XAM headers | unknown | **not retrievable** | UNKNOWN | `git clone` asked for credentials, so the repo is private, renamed or nonexistent. Only the fork below was inspected. |
| [proferabg/xkelib](https://github.com/proferabg/xkelib) (`main`) | Submodule actually used by both USB drivers | MIT (LICENSE: "Copyright (c) 2026 [cOz]"; README: "clean room hand made") | `a6353be8e81e1e5910f6b28183707caa75458c7c` (2026-09-03) | Candidate for the XDK-based build | Headers/def files for kernel and XAM exports. Needs the XDK toolchain to be useful. |
| [xenosworks/xsdk](https://github.com/xenosworks/xsdk) (`main`) | From-scratch GCC-based SDK; builds titles and (unverified) system-DLL plugins on Linux | MIT, plus BSD-3 portions (`THIRD_PARTY_NOTICES.md`) | `9e6de98f6b5d737bce0fecd2864edae94bdd2637` (2026-11-16) | **Preferred build candidate** | No Microsoft tooling, no SDK binaries, plugin build path documented (`docs/GUIDE.md`, "Plugins"). Its plugin support is itself marked unverified on a console. |
| `xeghosted/xex-wine-build` | Wine-based XEX build | unknown | **not retrievable** | UNKNOWN | Clone failed the same way; web search returned no matching repository. Needs a corrected URL. |

## Provenance and license concerns

1. NetUsb360's README states the driver ports a Microsoft driver from "early Xbox 360 development recoveries". The project rules forbid distributing proprietary Microsoft material. I did not copy anything from it and recommend XENON-BRIDGE stays clean-room: facts (ordinals, offsets, structure layouts) are cited, code is written independently.
2. GPL-2.0-only code cannot be linked into a project under a more permissive license. The XENON-BRIDGE license has not been chosen (see `KNOWN_LIMITATIONS.md`).
3. xsdk's own `docs/scope/69-usb-ethernet.md` plans a USB-Ethernet plugin on the same kernel with the same approach (facts cited, no code copied) but targets CDC-NCM and an RTL8156, not RNDIS.
