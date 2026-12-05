# Toolchain analysis

Nothing in this document was built or run: no XDK, no PowerPC cross-compiler and no console exists in this environment. Build verification is **BLOCKED**.

| Option | Source evidence | Valid retail title XEX | Plugin XEX-DLL | DashLaunch-compatible plugin |
|---|---|---|---|---|
| A. Official XDK + Visual Studio | NetUsb360 README and `CUsbEnet.vcxproj`: `CUsbEnet.sln`, Release\|Xbox 360, `DEVKIT_ONLY=0` for retail; output `NetUsb360.xex`. The XDK is proprietary and cannot be supplied or committed. | n/a, not tested here | Yes, demonstrated by NetUsb360's own release (its README reports it working on 17559) | Yes per NetUsb360's README (community report, not verified by me) |
| B. Linux + Wine + XDK | `xeghosted/xex-wine-build` could not be retrieved; no evidence | unknown | unknown | unknown |
| C. xsdk (GCC 15, `tools/elf2xex.py`, `src/xsdk_plugin.ld`) | xsdk `README.md`, `docs/GUIDE.md` "Plugins", `tools/elf2xex.py` (`--dll BASE`, module flags `0x0A`), `tools/check_plugin.py` | Yes per its README (console-tested milestones up to 58) | Built by design; **"unverified until milestone 69 step 4 runs on the console"** (`docs/GUIDE.md`) | Not demonstrated |
| D. Others (libxenon) | xsdk's `SCOPE.md` notes libxenon builds ELF for the Xenon loader, not retail XEX | no | no | no |

## `DEVKIT_ONLY=0`

Source-verified in NetUsb360 `Main.h`/`Main.cpp`: `DEVKIT_ONLY` defaults to 1. At runtime `Main::Init` computes `Devkit` from `*(PDWORD)0x8E038610 & 0x8000` and, if the build kind does not match the console, logs and calls `XexUnloadImage`. So `DEVKIT_ONLY=0` selects a retail-kernel build; without it the plugin unloads itself on a retail console.

## Recommendation (inference)

1. Prefer option C for a reproducible, legal Linux/CI build, because it needs no Microsoft binaries. Its plugin path is unproven, and it ships no kernel USB/Nic headers for this use (its milestone 69 is only planning them), so XENON-BRIDGE would have to add its own verified declarations.
2. Keep option A as the fallback for a developer with a legally obtained XDK (self-hosted runner label `xbox-build`, see `docs/build/CI_PIPELINE.md`).
3. Decide only after a minimal "hello plugin" is built with each toolchain and loaded by DashLaunch on the Trinity console. That test is hardware-blocked.

## Plugin XEX requirements

`tools/verify_xex.py --plugin` checks magic `XEX2`, header offsets, and that module flags contain the DLL bit (0x8) and not the title bit (0x1). Flag values are taken from xsdk's `tools/elf2xex.py` (`MODULE_TITLE = 0x1`, `MODULE_SYSTEM_DLL = 0x0A`). This proves file structure only, not that DashLaunch loads it.
