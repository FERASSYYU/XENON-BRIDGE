# CI pipeline (`.github/workflows/ci.yml`)

First run on GitHub (run 47522895928, commit `Fix cppcheck style findings`): all host jobs passed, including cppcheck, gcc -fanalyzer and 2 x 60 s libFuzzer; `xbox-build` was skipped. The first run (47522532071) failed on three cppcheck style findings, which were fixed.

| Job | Purpose | Fails when |
|---|---|---|
| `validate` | `tools/check_repo.py` (required files, broken Markdown links, empty docs, secret patterns, committed SDK-type binaries, empty submodules), YAML validity, tool compile, XEX verifier/packager self-test on synthetic files | any check fails, or the verifier accepts a bad file, or the packager accepts a missing XEX |
| `host-tests` | `make test` with gcc and clang; uploads per-check results | any check fails |
| `sanitizers` | `make sanitize` (ASan + UBSan, no recovery) | any sanitizer report or test failure |
| `static-analysis` | cppcheck (`--error-exitcode=1`) and `gcc -fanalyzer -Wconversion -Werror` | any finding |
| `fuzz` | libFuzzer on RNDIS and USB-descriptor parsers, 60 s each | any crash |
| `xbox-build` | Runs only if repository variable `XBOX_BUILD_ENABLED=true` on a self-hosted runner labelled `xbox-build`. Requires `src/xbox/` and `tools/build_xex.sh` (neither exists yet, so enabling it today **fails by design**), then `verify_xex.py --plugin`, then `package_release.py` (manifest, SHA256SUMS, zip) | build, verification or packaging fails |
| `ci-result` | Single gate. Prints the Xbox build as "NOT run, BLOCKED" when skipped instead of reporting it as passed | any non-xbox job failed, or xbox-build ran and failed |

A green CI means the host-side core is healthy. It does not mean a plugin was built or works. Release artifacts (`XENON-BRIDGE.xex`, `build-manifest.json`, `SHA256SUMS.txt`, `build.log`, `XENON-BRIDGE.zip`) come only from `xbox-build`. Debug symbols are not produced yet.
