# Known limitations

- No Xbox code exists. Only the portable core and its host tests.
- Not built, not loaded, not run on any console. Compatibility with Trinity/17559, DashLaunch or any Android phone is **unclaimed**.
- Network integration is unresolved: NetUsb360 joins XNet by detouring `Nic*` kernel exports using fixed 17559 addresses; the equivalent for XENON-BRIDGE is unwritten and unverified.
- RNDIS control transport over USB (encapsulated commands, interrupt notifications) is unverified and unimplemented. Offsets for QUERY/SET are assumed to follow the data-header convention.
- Android RNDIS behaviour varies by device; the synthetic descriptor in tests is not a phone capture.
- NetUsb360/CUsbEnet source must not be copied: GPL-2.0-only and a stated Microsoft-driver provenance (see `docs/research/DEPENDENCY_AUDIT.md`).
- XENON-BRIDGE has **no license file yet**. The owner must choose one; that choice constrains what may be incorporated.
- CI host jobs pass on GitHub (run 47522895928), but only 60 s of libFuzzer per target has run, and the `xbox-build` job has never executed.
- Guide menu integration is unresearched and may be impossible.
