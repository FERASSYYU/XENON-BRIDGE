# Build status (REV4)

Updated 2026-12-05. Branch `feature/host-core-and-ci`.

## Result: XEX PRODUCED on GitHub-hosted runner (H0 and structural H1 met)

Workflow: `.github/workflows/xex-build.yml`, run **47549901200**, job `build-xex`: **success**.

| Item | Value | Evidence |
|---|---|---|
| Toolchain | xsdk `9e6de98f6b5d737bce0fecd2864edae94bdd2637`, GCC 15.3.0, binutils 2.47, newlib 4.6.0.20260123 (bootstrap downloads, SHA-256 verified by xsdk's script) | job log, `Build toolchain` step |
| Probe XEX | `xenon_bridge_probe.xex`, 16384 bytes | job log, `XEX2 container check: PASS` |
| SHA-256 | `505dd329a1eae151dfebc99aad4f01a39b1f7afd0510d3e6fd34599a725cef6d` | job log, `package_release.py` output |
| Structure | magic `XEX2`, module_flags `0x0A` (DLL bit set, title bit clear), pe_data_offset 4096, optional headers 4 | `tools/verify_xex.py --plugin`: `XEX structure: OK` |
| Plugin base | `0x91429000` (from xsdk notes; NOT checked against any console) | workflow input default |

The artifact zip could not be downloaded to this session (proxy refused the storage host), so the checksum above is taken from the job log. Download `xenon-bridge-probe-xex` from the run page to confirm it.

## What this does and does not prove
- Proves: the XEX2 probe compiles and links with xsdk's plugin path on a clean Linux runner, and its header marks it as a system-DLL module.
- Does NOT prove: DashLaunch loads it (H2), that it writes its log on a console (H3), or that it is stable. Those are hardware steps and remain BLOCKED.

## Notes on CI
- The toolchain cache was not restored in run 47549901200 (cache miss), so the bootstrap ran again (about 25 minutes). The earlier run that built it did not leave a usable cache entry.
- Fixed during this pass: `build_xex_probe.sh` now builds `build/libxsdk.a` as well as `libxsdk_plugin.a`, which CMake's compiler check needs.

## Next hardware-facing steps
1. Pick a `PLUGIN_BASE` not used by any module on the console. Do not reuse one.
2. Load the XEX through DashLaunch on the Trinity console (H2) and check the log file (H3).
