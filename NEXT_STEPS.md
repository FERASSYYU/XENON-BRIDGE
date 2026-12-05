# Next engineering actions

1. Review and merge branch `feature/host-core-and-ci` (CI host jobs are green).
2. Owner decisions: project license; correct URLs for `Free60Project/xkelib` and `xeghosted/xex-wine-build`; which toolchain to target (xsdk or a legal XDK).
3. Capture descriptors from the target phone with tethering on (procedure still to be written, Phase 4) so descriptor handling can be validated.
4. Finish audits: CUsbEnet comparison, xkelib API map, NetUsb360 threading/memory/teardown; record each USB and Nic API with evidence level.
5. Add a mock USB transport and integration tests (init, query, set, removal, recovery).
6. Build a minimal "hello" plugin with the chosen toolchain and test DashLaunch loading on the Trinity (hardware).
