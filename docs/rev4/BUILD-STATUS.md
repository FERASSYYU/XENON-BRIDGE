# Build status (REV4 pass)

Date: 2026-12-05. Branch `feature/host-core-and-ci`. Not pushed (REV3 git-safety rule: no push without explicit authorization).

| Item | Status | Evidence |
|---|---|---|
| Host core and REV3 tests | Pass | `make test` 171 checks; `make rev3` all groups pass |
| xex_probe syntax against real xsdk headers | Pass (compile check only) | `gcc -std=c99 -fsyntax-only -I<xsdk>/include -I<xsdk>/include/xsdk xex_probe/plugin_probe.c` with xsdk `main` checkout (2026-11-16) |
| PowerPC cross-compiler (`powerpc-xsdk-elf-gcc`) | **Not available** | xsdk bootstrap downloads GNU binutils/GCC/newlib from ftp.gnu.org and sourceware.org; both return no connection (HTTP 000) from this environment |
| Prebuilt xsdk toolchain | **Not available** | No GitHub release on `xenosworks/xsdk`; GitHub API access to other repos is restricted |
| `XENON-BRIDGE.xex` (H0) | **BLOCKED** | Requires the toolchain above. No XEX was produced. Nothing was faked. |
| XEX structure verification (H1) | BLOCKED | `tools/verify_xex.py --plugin` is ready and self-tested on synthetic headers only |
| DashLaunch load (H2) | BLOCKED | No XEX, no console |

## Exact commands to reproduce on a Linux host with network access

```sh
git clone https://github.com/xenosworks/xsdk ~/xsdk
export XSDK_ROOT="$HOME/xsdk" XSDK_TOOLCHAIN="$HOME/xsdk-gcc"
PLUGIN_BASE=0x91429000 ./tools/build_xex_probe.sh --bootstrap   # ~10 GB disk, 136 MB downloads
python3 tools/verify_xex.py --plugin build/xex-probe/<probe>.xex
```

`PLUGIN_BASE` is a placeholder from xsdk notes. It must be checked against the console's loaded modules before any load test, as `docs/XEX-BUILD-PATH.md` says.

## Not done in this pass
- No Xbox USB host code, no RNDIS transport, no XNet integration. The REV3 documents already state these are missing.
- No diagnostic log writer on the console beyond the probe's two lines.
