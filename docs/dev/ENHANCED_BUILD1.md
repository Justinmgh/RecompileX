# Enhanced build 1: iPad compiler diagnostics

## Scope and credits

Maintainer and device tester: Justinmgh (Justin Schierloh). Implementation and diagnostic analysis developed with ChatGPT. This is a downstream experimental fork of [RecompileX by icbto09](https://github.com/icbto09/RecompileX), itself based on [AnyPS5 by boykopovar and contributors](https://github.com/boykopovar/AnyPS5). Respect all upstream notices and the GPL-2.0-only license.

## Reproduction

On an M5 iPad Pro running iPadOS 27.4, the small compile/link challenge returned 34204 after installation through LiveContainer. A local game conversion reported 41,688 functions and 6,716,791 translated instructions, then completed two of 35 compile units. A subsequent run reused the two cached objects and made no observable progress. Cancellation remained pending. These observations do not prove a deadlock or an out-of-memory condition.

## Changes

- Persistent compiler-job selector in RxProbe: one, two or three worker jobs. One job is the default for this diagnostic build. Choose before conversion; it is disabled during conversion.
- Report the pending and cached counts before compiling, the start of each individual source (name and file size), and its completion time. Cache write errors are reported rather than silently ignored.
- Log a heartbeat every 15 seconds while the conversion is active, including process CPU utilization (100% = one logical core), physical memory footprint, available process memory and thermal state. These are process-level measurements including LiveContainer overhead if hosted there.
- Clarify cooperative cancellation: an in-process Clang invocation cannot be forcibly interrupted by this change. Cancellation stops scheduling at the next observed boundary, then waits for existing workers to return.
- Keep the existing source partitioning (32 parts for jobs 1–3), -O1 arguments, object-cache key and publication format. Switching from three to one job should not invalidate matching cached objects at the same translator/toolchain revision. Upstream changes can nevertheless invalidate keys.
- No changes to the game runtime, renderer, game logic, translated instruction semantics, signing or JIT behavior.

The heartbeat runs on the app's main run loop. If the UI itself is suspended or hangs, it may not fire. A heartbeat alone does not establish forward compiler progress.

## Validation

Portable scheduler test (fake compiler, not LLVM):
```sh
python3 tools/ios/tests/test_compile_scheduler.py
```

It exercises the actual scheduler body with a fake compiler and a standard-thread adapter: one and three worker modes, start-before-finish notifications, bounded concurrency, cancellation between jobs, pre-cancellation, empty queue and failure. This does not validate LLVM compilation, Apple SDK compatibility or on-device behavior.

Physical-device acceptance, after an authorized iOS build:

1. Install the matching RxProbe release, retaining the existing app data/cache and unsigned originals.
2. Run Compile Challenge, Package IPA and launch the installed challenge; verify its native return matches the expected value.
3. Choose 1 job and repeat the same conversion. Compare the cache count to the earlier run and verify a source-start line plus periodic heartbeat.
4. Save the log with Copy or Export. If a single source takes longer than expected, note its name, source size, elapsed time, CPU and available memory. Do not equate elapsed time with a deadlock.
5. Request cancellation and observe the pending status; verify no newly claimed jobs after cancellation is observed. In-flight compilation is cooperative only. If needed, stop the app after saving the log; completed cache entries should survive.
6. Retry with 2 or 3 jobs only if the single-job run is healthy and memory allows. Measure total time and compare.
7. Only a successful link, export, installation and game startup establishes end-to-end success.

## Manual public GitHub Actions build

The downstream **Enhanced RxProbe toolchain IPA** workflow is registered on the
default branch as well as this feature branch. Its job is restricted to this
public fork and `feature/m5-build1-diagnostics`; selecting main intentionally
skips the build. No Copilot or Codemagic is needed. Use a standard
`macos-26-intel` runner (Intel host, ARM64 iOS output), two LLVM build workers,
and the six-hour job timeout. Public standard runners are free under GitHub's
current billing rules, subject to service limits and availability.

1. Open Actions and enable workflows for the public fork if prompted.
2. Select **Enhanced RxProbe toolchain IPA**, then **Run workflow**.
3. Select `feature/m5-build1-diagnostics` in the branch dropdown and run it.
4. Download the `Enhanced-RxProbe-Build1` artifact after success. Preserve
   `RxProbe-unsigned.ipa` and import `RxProbe-unsigned.zip` via LiveContainer.
5. Apply the physical-device acceptance procedure above.

The pinned LLVM sources and Zydis are retrieved from the recorded revisions.
The installed iOS compiler prefix is cached by LLVM revision, build scripts
and the Apple toolchain fingerprint, saved before the application build.
The temporary LLVM build directory is removed before linking RxProbe.
The compiler and app build log artifacts are separate and do not contain game
files. The first cold build may take hours or fail if the hosted runner has
insufficient disk space, memory or time. The workflow is syntax-checked only
until a real GitHub-hosted run succeeds; no device compatibility is implied.

## Deferred

Smaller translation units or function-level splitting, optional optimization profiles, intra-Clang cancellation and deeper LLVM profiling are separate changes. Changing partitioning or compiler flags can invalidate the object cache; measure the baseline first. No successful iOS cloud build, app-code merge or device compatibility claim is made by this diagnostic batch.
