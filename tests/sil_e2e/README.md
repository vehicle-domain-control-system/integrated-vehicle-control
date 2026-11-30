# Final SIL evidence and reproduction paths

This directory preserves the ten adapters used for the existing 2026-11-30 SIL results. This archival change ran **no tests, no ARM/ESP-IDF build and no Flash/Debug**. The C/Kotlin test logic, scenarios, expected results and wire bytes are unchanged. CMake and PowerShell paths were parameterized. Status: **REPRODUCTION_NOT_RUN**.

The root-level archive is shared by the personal Domain repository and the team repository. In the team repository, product code remains under `firmware/`; this cross-ECU evidence directory does not replace `firmware/DOMAIN/tests` or any owner's product files. The report is `docs/FINAL_SIL_TEST_REPORT.md`; results are `docs/test-results/final-sil/`.

## Source revisions

| Input | Repository / exact revision | Source directory |
|---|---|---|
| Domain Production and its bundled Network | `vehicle-domain-control-system/integrated-vehicle-control` at `5359ed06a6ef5439b7f4110a3f28bd205a40e75d` | `firmware/DOMAIN` (67 Domain C/H and 105 bundled Network files were compared in the original review) |
| CIS | same team repository, `74e2abdda3c0dcf8ac2fe6f7d1dfd4a693ccaf55` | `firmware/CIS` |
| VSS | same team repository, `8fcf25cc6d1ac62020a316fbb84bba61e9ca52ad` | `firmware/vss` |
| ESP32 tested local checkout | `kyu-choi/ESP32-Gateway`, `da982d6cc512302f74fc3bfae1a7724b284c7c53` | repository root |
| ESP32 recoverable team equivalent | team PR #119, `4b59965f889fb0330e68c5edfcde14fcc18c2ee3` | `firmware/ESP32`; 106 selected source/fixture files match after LF normalization, including `domain_peer.c` |
| Android tested local checkout | `kyu-choi/integrated-vehicle-control-mobile`, `5978ca704e4ef0b8a07eee5d80ab0587bae8eb28` | repository root |
| Android team equivalent | team PR #118, `8b75fcce9ee027b477a6da52e5c69d68fa295622` | `mobile`; prior review compared 147 KT/KTS/XML files |
| Original Domain Git Host inputs | `kyu-choi/S32K344-Domain-controller`, `fcef617360e13e12248ffee613c232550ad97bcc` plus preserved differences | selected `src/` and `tests/host/`, see `fixtures/snapshots/domain_git/snapshot.json` |
| Network E2E / legacy inputs | **local snapshots, not independent commits** | baseline team `firmware/network` at `5359ed0` plus the actual differences recorded below |

Obtain the repositories and the exact commit objects with normal Git access. The local ESP32/Android HEADs and their team equivalents are distinct identifiers; the file comparisons do not make them the same commit. PR #118/#119 remain unmerged product dependencies.

## Recover snapshots and fixtures

`fixtures/dependency_index.json` lists the snapshots and the older ESP32 PRs. Every `snapshot.json` records the baseline repository/commit/path, each selected relative source path, original byte SHA256, LF-normalized SHA256, and whether the content comes from a Git blob or an actual preserved difference file. The `content_digest` is SHA256 over sorted `path<TAB>lf_sha256<LF>` records, not a Git commit.

1. Choose a new dependency checkout/export location, leaving the original Production and Dirty Worktrees untouched.
2. For each file in the snapshot manifest, recover the exact `git_blob` from the named repository, or copy the actual file at its `recovery` path in this archive. Use the manifest's selected list rather than silently adding newer files. The E2E Network and legacy Network are separate snapshots.
3. Check the recovered file's LF-normalized SHA256. Git checkout/archive may normalize CRLF; the original byte hash and CRLF count remain recorded. If exact original bytes are required, restore the recorded line ending convention and check the original hash too. No restored environment was executed during archival.
4. Use `fixtures/DOMAIN/tests/host/test_domain_network_admission_bridge.c` for `SIL_FIXTURE_ROOT/DOMAIN/tests/host`. Legacy Publisher/Context/Dispatch sources and small historical overlays are under `fixtures/legacy/`.
5. `fixtures/path_adaptations.json` records README and legacy-script path redactions. For these published copies use `archived_sha256`; their original Git blobs/local original files are identified separately. No published script is claimed to have been executed.

Network E2E has 284 selected files, 30 actual difference files; legacy Network has 283 selected files, 12 actual difference files. The Domain Git Host snapshot has 36 selected files, 16 actual differences, kept under fixture storage rather than written into product paths. ESP32 106 and VSS Host 79 selected files are recoverable from their recorded team commits with no source differences. This is source/fixture recovery metadata, not a new integration harness.

The 15 older-only hardware test files from each of #83 and #89 are physically retained in `fixtures/esp32_hardware/pr83/` and `pr89/`. They cover GPIO26/27 input, GPIO27 output and UART2 loopback. The two PR versions are retained independently even when blobs match. README paths are redacted; actual C/build/default-config files are preserved. These hardware tests were **not run** here. Their preservation does not authorize closing either PR.

## Environment variables

Set these paths to independently restored sources; do not point them at a worktree that a recovery operation might overwrite.

| Variable | Meaning |
|---|---|
| `TEAM_REPO_ROOT` | Git checkout containing the team commit objects; used only for the existing minimal CIS extraction fallback |
| `DOMAIN_PROJECT_ROOT` | restored `firmware/DOMAIN` Production-compatible source root, with its own `network/` |
| `NETWORK_ROOT` | separately restored E2E Network snapshot |
| `NETWORK_LEGACY_ROOT` | separately restored older Network snapshot for the report's earlier commands |
| `CIS_PROJECT_ROOT` | restored `firmware/CIS`; if unset, runner uses `_build/additional_e2e/cis/firmware/CIS` and the existing pinned Git extraction |
| `VSS_PROJECT_ROOT` | restored `firmware/vss` |
| `ESP32_PROJECT_ROOT` | restored ESP32 source root including its existing Host tests/mocks |
| `ANDROID_PROJECT_ROOT` | Android Gradle root (`mobile` in the team revision) |
| `SIL_FIXTURE_ROOT` | this archive's `tests/sil_e2e/fixtures` |
| `SIL_BUILD_ROOT` | short, writable external build path chosen by the operator |
| `CMAKE_PATH`, `GCC_PATH`, `MAKE_PATH` | CMake, MinGW gcc and mingw32-make executables |

Historical caches identify CMake `3.31.6-msvc6`, GNU C compiler `14.2.0`, and `MinGW Makefiles`. Portable C targets use the original strict warnings; existing ESP32/benchmark fixtures keep their GNU/C11 exceptions. Android also requires a compatible JDK/SDK, Gradle wrapper dependencies and the offline cache used by the previous execution. SDKs, caches and third-party binaries are not archived.

Once dependencies and variables are restored, the existing command is:

```powershell
$env:SIL_FIXTURE_ROOT = Join-Path (Get-Location) 'tests/sil_e2e/fixtures'
powershell -NoProfile -ExecutionPolicy Bypass -File tests/sil_e2e/run_e2e.ps1
# Only if matching stage executables already exist in SIL_BUILD_ROOT:
powershell -NoProfile -ExecutionPolicy Bypass -File tests/sil_e2e/run_e2e.ps1 -SkipBuild
```

**These commands were not executed in this archival task.** The runner writes new results under `_build/additional_e2e`; it does not overwrite the archived `docs/test-results/final-sil` evidence. Empty outputs for blocked cases are intentionally preserved.

For offline inspection, use the archived `artifacts/`, Android XML and logs directly. `artifact_manifest.json` covers all 54 byte-identical Frame/Payload files. `sanitization_index.json` records raw and archived hashes/encodings for logs/XML. The 32 original Android suites contain 404 tests; the additional XML contains one test. Combining those numbers does not mean a 405-test regression was rerun.

## Remaining limits

Legacy full-CTest configurations and their original caches were not reconstructed. Existing Windows path, initializer and EXCLUDE_FROM_ALL limitations remain documented. Recovery still requires the named Git repositories/objects and external toolchains/Android caches; it is not a self-contained SDK image. Console-only Publisher/Context/Dispatch results that lacked a standalone log cannot be recovered as a new raw log; the original numerical results and sources remain in the report and fixtures.

Do not delete the original local `_build`, Worktrees, temporary source extracts or fixtures based on this archive alone. No runtime reproduction or hardware validation has occurred. Alive Provider, CIS/VSS Status SOURCE_AGE TTL, continuous Monitoring, same-session reconnection, whole-ECU continuous E2E and real control remain blocked/unverified. Hardware Gate=false, CAN0 STB HIGH safety configuration, SessionReady=false and vehicle control/Auto Unlock disabled are unchanged.
