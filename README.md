# XENON-BRIDGE

Goal: an Xbox 360 plugin that lets an Android phone share its internet with the console through USB tethering (RNDIS first). Target: Xbox 360 S Trinity, kernel 17559, loaded by DashLaunch.

**Status: early. No Xbox plugin exists yet and nothing has been tested on a console.** What exists is a host-testable core in `src/core/` plus research and CI. See [PROJECT_STATUS.md](PROJECT_STATUS.md) for an evidence-based ledger and [KNOWN_LIMITATIONS.md](KNOWN_LIMITATIONS.md).

```
make test       # host protocol tests
make sanitize   # same under ASan + UBSan
make fuzz       # libFuzzer targets (needs clang with libFuzzer runtime)
```

Docs: [dependency audit](docs/research/DEPENDENCY_AUDIT.md), [RNDIS notes](docs/protocol/RNDIS_PROTOCOL_SPECIFICATION.md), [toolchain analysis](docs/build/TOOLCHAIN_ANALYSIS.md), [CI](docs/build/CI_PIPELINE.md), [hardware test plan](docs/testing/TRINITY_HARDWARE_TEST_PLAN.md).

Safety rules: no NAND writes, no flashing, no persistent kernel changes; the plugin is removed by taking it out of `launch.ini`.
