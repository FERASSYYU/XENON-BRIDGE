# Hardware validation required

Nothing in this repository has run on an Xbox 360. Milestones (from the emergency directive) and their state:

| Milestone | Criterion | State |
|---|---|---|
| H0 | Plugin builds | BLOCKED (no toolchain here) |
| H1 | XEX verified as system plugin | BLOCKED (depends on H0) |
| H2 | DashLaunch loads plugin | BLOCKED (depends on H1, console needed) |
| H3 | Plugin writes startup diagnostics | BLOCKED; the probe writes two lines to `\\Device\\Harddisk0\\Partition1\\xenon_bridge_probe.log` once built |
| H4 | Xbox detects Android phone | NOT RUN |
| H5 | USB descriptors captured | NOT IMPLEMENTED (no Xbox USB transport) |
| H6 | RNDIS interfaces/endpoints identified | Host parser only (`xb_usb_find_rndis`, `xb_wire.h`) |
| H7 | RNDIS initialization succeeds | Host packet/message builders only; no USB transport |
| H8 | Ethernet frames transfer | NOT RUN |
| H9 | Xbox receives network configuration | NOT IMPLEMENTED |
| H10 | Internet connectivity | NOT RUN |
| H11 | Xenon Now access | NOT RUN |

## Safety conditions for the first console test
- Use a probe XEX only; do not load any module at a base already used on the console.
- Verify the plugin base against the console's loaded-module map first.
- The plugin is disabled by removing it from DashLaunch `launch.ini`.
- No NAND writes, no flashing, no persistent kernel patches.
